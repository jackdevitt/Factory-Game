// File: src/systems/map_creator_system.cpp
// Purpose: Debug in-game tile map painting and export workflow.

#include "systems/map_creator_system.h"

#include "core/app.h"
#include "core/config.h"
#include "levels/map_text_io.h"
#include "math/iso_math.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_image.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

struct PaletteEntry {
    std::string relativePath;
    SDL_Texture* texture = nullptr;
};

std::vector<PaletteEntry> g_palette;

constexpr float kCameraSpeedTilesPerSecond = 14.0f;

constexpr SDL_FRect kExportButtonRect = {12.0f, 12.0f, 110.0f, 30.0f};
constexpr SDL_FRect kPaletteButtonRect = {130.0f, 12.0f, 110.0f, 30.0f};
constexpr SDL_FRect kModalRect = {0.0f, 0.0f, 560.0f, 360.0f};

constexpr int kPaletteColumns = 4;
constexpr int kPaletteRows = 3;
constexpr int kPaletteItemsPerPage = kPaletteColumns * kPaletteRows;

constexpr SDL_FRect kPrevPageButtonRect = {0.0f, 0.0f, 90.0f, 30.0f};
constexpr SDL_FRect kNextPageButtonRect = {0.0f, 0.0f, 90.0f, 30.0f};

bool pointInRect(float x, float y, const SDL_FRect& rect) {
    return x >= rect.x &&
        x <= (rect.x + rect.w) &&
        y >= rect.y &&
        y <= (rect.y + rect.h);
}

std::string trim(std::string value) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

std::string normalizeRelativePath(std::string path) {
    path = trim(path);
    std::replace(path.begin(), path.end(), '\\', '/');
    const std::string imagesPrefix = "images/";
    if (path.rfind(imagesPrefix, 0) == 0) {
        path.erase(0, imagesPrefix.size());
    }
    return path;
}

SDL_FRect centeredModalRect() {
    return {
        (WINDOW_WIDTH - kModalRect.w) * 0.5f,
        (WINDOW_HEIGHT - kModalRect.h) * 0.5f,
        kModalRect.w,
        kModalRect.h
    };
}

SDL_FRect prevButtonRect(const SDL_FRect& modalRect) {
    return {
        modalRect.x + 16.0f,
        modalRect.y + modalRect.h - 42.0f,
        kPrevPageButtonRect.w,
        kPrevPageButtonRect.h
    };
}

SDL_FRect nextButtonRect(const SDL_FRect& modalRect) {
    return {
        modalRect.x + modalRect.w - kNextPageButtonRect.w - 16.0f,
        modalRect.y + modalRect.h - 42.0f,
        kNextPageButtonRect.w,
        kNextPageButtonRect.h
    };
}

struct PaletteButton {
    int tileType = 0;
    SDL_FRect rect = {0.0f, 0.0f, 0.0f, 0.0f};
};

int maxPalettePage() {
    if (g_palette.empty()) {
        return 0;
    }
    return static_cast<int>((g_palette.size() - 1) / static_cast<size_t>(kPaletteItemsPerPage));
}

std::vector<PaletteButton> buildPaletteButtons(const SDL_FRect& modalRect, int page) {
    std::vector<PaletteButton> buttons;
    buttons.reserve(kPaletteItemsPerPage);

    constexpr float padX = 18.0f;
    constexpr float padY = 56.0f;
    constexpr float cellW = 128.0f;
    constexpr float cellH = 82.0f;
    constexpr float tileW = 108.0f;
    constexpr float tileH = 56.0f;

    const int startIndex = std::max(0, page) * kPaletteItemsPerPage;
    const int endIndex = std::min(static_cast<int>(g_palette.size()), startIndex + kPaletteItemsPerPage);

    for (int paletteIndex = startIndex; paletteIndex < endIndex; ++paletteIndex) {
        const int localIndex = paletteIndex - startIndex;
        const int col = localIndex % kPaletteColumns;
        const int row = localIndex / kPaletteColumns;
        const float cellX = modalRect.x + padX + col * cellW;
        const float cellY = modalRect.y + padY + row * cellH;

        buttons.push_back({
            paletteIndex,
            {
                cellX + (cellW - tileW) * 0.5f,
                cellY + (cellH - tileH) * 0.5f,
                tileW,
                tileH
            }
        });
    }

    return buttons;
}

SDL_FPoint screenToWorld(float screenX, float screenY, float cameraX, float cameraY) {
    const float relX = screenX - WINDOW_WIDTH * 0.5f;
    const float relY = screenY - WINDOW_HEIGHT * 0.5f;

    const float a = relX / (TILE_WIDTH * 0.5f);
    const float b = relY / (TILE_HEIGHT * 0.5f);

    return {
        cameraX + (a + b) * 0.5f,
        cameraY + (b - a) * 0.5f
    };
}

void updateHoveredTile(App& app) {
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    SDL_GetMouseState(&mouseX, &mouseY);

    const SDL_FPoint world = screenToWorld(mouseX, mouseY, app.mapCreator.camera.x, app.mapCreator.camera.y);

    const int col = static_cast<int>(std::floor(world.x + 0.5f));
    const int row = static_cast<int>(std::floor(world.y + 0.5f));

    if (row < 0 || row >= static_cast<int>(app.map.tiles.size())) {
        app.mapCreator.hoveredTile = {-1, -1};
        return;
    }
    if (col < 0 || col >= static_cast<int>(app.map.tiles[static_cast<size_t>(row)].size())) {
        app.mapCreator.hoveredTile = {-1, -1};
        return;
    }

    app.mapCreator.hoveredTile = {col, row};
}

void setStatus(App& app, const std::string& text, Uint64 durationMs = 3000) {
    app.mapCreator.statusText = text;
    app.mapCreator.statusUntilTicks = SDL_GetTicks() + durationMs;
}

bool isHoverValid(const App& app) {
    const int col = app.mapCreator.hoveredTile.x;
    const int row = app.mapCreator.hoveredTile.y;
    if (row < 0 || row >= static_cast<int>(app.map.tiles.size())) {
        return false;
    }
    if (col < 0 || col >= static_cast<int>(app.map.tiles[static_cast<size_t>(row)].size())) {
        return false;
    }
    return true;
}

bool isTileTypeValid(int tileType) {
    return tileType >= 0 && tileType < static_cast<int>(g_palette.size());
}

void paintHoveredTile(App& app, int tileType) {
    if (!isHoverValid(app) || !isTileTypeValid(tileType)) {
        return;
    }

    const int col = app.mapCreator.hoveredTile.x;
    const int row = app.mapCreator.hoveredTile.y;
    app.map.tiles[static_cast<size_t>(row)][static_cast<size_t>(col)] = tileType;
}

void eraseHoveredTile(App& app) {
    if (!isHoverValid(app)) {
        return;
    }

    const int col = app.mapCreator.hoveredTile.x;
    const int row = app.mapCreator.hoveredTile.y;
    app.map.tiles[static_cast<size_t>(row)][static_cast<size_t>(col)] = VOID_TILE;
}

std::string resolveExportPath() {
    std::filesystem::path root = std::filesystem::current_path();

    const char* basePathRaw = SDL_GetBasePath();
    if (basePathRaw && *basePathRaw) {
        std::filesystem::path basePath = std::filesystem::path(basePathRaw).lexically_normal();

        // App binaries are emitted to <repo>/output, so parent folder is repo root.
        if (!basePath.empty() && basePath.filename() == "output") {
            root = basePath.parent_path();
        } else {
            root = basePath;
        }
    }

    return (root / MAP_CREATOR_EXPORT_FILE).string();
}

void destroyPaletteTextures() {
    for (auto& entry : g_palette) {
        if (entry.texture) {
            SDL_DestroyTexture(entry.texture);
            entry.texture = nullptr;
        }
    }
    g_palette.clear();
}

std::vector<std::filesystem::path> imageRootCandidates() {
    std::vector<std::filesystem::path> candidates;
    candidates.push_back(std::filesystem::current_path() / "images");

    const char* basePathRaw = SDL_GetBasePath();
    if (basePathRaw && *basePathRaw) {
        const std::filesystem::path basePath = std::filesystem::path(basePathRaw);
        candidates.push_back(basePath / "images");
        candidates.push_back(basePath.parent_path() / "images");
    }

    return candidates;
}

bool resolveImagesRoot(std::filesystem::path& outRoot, std::string& errorOut) {
    for (const auto& candidate : imageRootCandidates()) {
        const auto envPath = candidate / "environment";
        if (std::filesystem::exists(envPath) && std::filesystem::is_directory(envPath)) {
            outRoot = candidate.lexically_normal();
            return true;
        }
    }

    errorOut = "Could not locate images/environment directory.";
    return false;
}

bool discoverEnvironmentPngs(
    const std::filesystem::path& imagesRoot,
    std::vector<std::string>& outRelativePaths,
    std::string& errorOut
) {
    const std::filesystem::path envRoot = imagesRoot / "environment";
    if (!std::filesystem::exists(envRoot)) {
        errorOut = "Missing directory: " + envRoot.string();
        return false;
    }

    outRelativePaths.clear();
    for (const auto& entry : std::filesystem::recursive_directory_iterator(envRoot)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        const auto ext = entry.path().extension().string();
        std::string lowerExt = ext;
        std::transform(lowerExt.begin(), lowerExt.end(), lowerExt.begin(), ::tolower);
        if (lowerExt != ".png") {
            continue;
        }

        std::filesystem::path rel = std::filesystem::relative(entry.path(), imagesRoot);
        outRelativePaths.push_back(normalizeRelativePath(rel.generic_string()));
    }

    std::sort(outRelativePaths.begin(), outRelativePaths.end());
    outRelativePaths.erase(std::unique(outRelativePaths.begin(), outRelativePaths.end()), outRelativePaths.end());

    if (outRelativePaths.empty()) {
        errorOut = "No PNG files found under images/environment.";
        return false;
    }

    return true;
}

bool rebuildPalette(SDL_Renderer* renderer, const std::vector<std::string>& preferredOrder, std::string& errorOut) {
    destroyPaletteTextures();

    std::filesystem::path imagesRoot;
    if (!resolveImagesRoot(imagesRoot, errorOut)) {
        return false;
    }

    std::vector<std::string> discoveredPaths;
    if (!discoverEnvironmentPngs(imagesRoot, discoveredPaths, errorOut)) {
        return false;
    }

    std::unordered_set<std::string> discoveredSet(discoveredPaths.begin(), discoveredPaths.end());
    std::unordered_set<std::string> used;
    std::vector<std::string> finalPaths;
    finalPaths.reserve(discoveredPaths.size());

    for (const auto& preferred : preferredOrder) {
        const std::string normalized = normalizeRelativePath(preferred);
        if (normalized.empty()) {
            continue;
        }
        if (!discoveredSet.count(normalized) || used.count(normalized)) {
            continue;
        }
        finalPaths.push_back(normalized);
        used.insert(normalized);
    }

    for (const auto& discovered : discoveredPaths) {
        if (used.count(discovered)) {
            continue;
        }
        finalPaths.push_back(discovered);
        used.insert(discovered);
    }

    for (const auto& relPath : finalPaths) {
        SDL_Texture* texture = IMG_LoadTexture(renderer, (imagesRoot / relPath).string().c_str());
        if (!texture) {
            SDL_Log("MapCreator failed to load %s: %s", relPath.c_str(), SDL_GetError());
        }
        g_palette.push_back({relPath, texture});
    }

    if (g_palette.empty()) {
        errorOut = "No usable textures loaded from images/environment.";
        return false;
    }

    return true;
}

std::vector<std::string> palettePathsInOrder() {
    std::vector<std::string> paths;
    paths.reserve(g_palette.size());
    for (const auto& entry : g_palette) {
        paths.push_back(entry.relativePath);
    }
    return paths;
}

void exportMap(App& app) {
    std::string error;
    const std::string outputPath = resolveExportPath();
    const std::vector<std::string> palettePaths = palettePathsInOrder();
    if (!map_text_io::writeMapFileFromDenseWithPalette(outputPath, app.map.tiles, palettePaths, VOID_TILE, error)) {
        setStatus(app, "Export failed: " + error, 5000);
        SDL_Log("MapCreator export failed: %s", error.c_str());
        return;
    }

    setStatus(app, "Exported: " + outputPath, 5000);
    SDL_Log("MapCreator export wrote: %s", outputPath.c_str());
}

void loadFromSourceOrScratch(App& app) {
    app.map.tiles.assign(MAP_ROWS, std::vector<int>(MAP_COLS, VOID_TILE));
    app.map.items.clear();
    app.map.levelId = "map_creator";
    app.map.exitTargetLevelId.clear();
    app.map.exitZoneStartCol = -1;
    app.map.exitZoneEndCol = -1;
    app.map.exitZoneStartRow = -1;
    app.map.exitZoneEndRow = -1;

    std::vector<std::string> preferredPalettePaths;

    const std::string sourcePath = MAP_CREATOR_SOURCE_MAP;
    if (!sourcePath.empty()) {
        std::string error;
        if (!map_text_io::loadDenseTilesFromFile(sourcePath, MAP_ROWS, MAP_COLS, app.map.tiles, error)) {
            setStatus(app, "Source load failed, using scratch map.", 5000);
            SDL_Log("MapCreator source map load failed for %s: %s", sourcePath.c_str(), error.c_str());
        } else {
            setStatus(app, "MapCreator source map loaded: " + sourcePath, 5000);
        }

        std::string paletteError;
        if (!map_text_io::loadTilePaletteFromFile(sourcePath, preferredPalettePaths, paletteError)) {
            // Optional section; fallback to discovery order only.
            preferredPalettePaths.clear();
        }
    } else {
        setStatus(app, "MapCreator scratch map loaded.");
    }

    std::string paletteBuildError;
    if (!rebuildPalette(app.renderer, preferredPalettePaths, paletteBuildError)) {
        setStatus(app, "Palette load failed: " + paletteBuildError, 5000);
        SDL_Log("MapCreator palette load failed: %s", paletteBuildError.c_str());
    }
}

void handlePaletteClick(App& app, float mouseX, float mouseY) {
    const SDL_FRect modal = centeredModalRect();

    const SDL_FRect prevRect = prevButtonRect(modal);
    const SDL_FRect nextRect = nextButtonRect(modal);
    if (pointInRect(mouseX, mouseY, prevRect)) {
        app.mapCreator.palettePage = std::max(0, app.mapCreator.palettePage - 1);
        return;
    }
    if (pointInRect(mouseX, mouseY, nextRect)) {
        app.mapCreator.palettePage = std::min(maxPalettePage(), app.mapCreator.palettePage + 1);
        return;
    }

    const std::vector<PaletteButton> buttons = buildPaletteButtons(modal, app.mapCreator.palettePage);
    for (const auto& button : buttons) {
        if (pointInRect(mouseX, mouseY, button.rect)) {
            app.mapCreator.selectedTileType = button.tileType;
            app.mapCreator.paletteOpen = false;
            return;
        }
    }
}

void drawButton(SDL_Renderer* renderer, const SDL_FRect& rect, const char* label, bool highlighted) {
    if (highlighted) {
        SDL_SetRenderDrawColor(renderer, 65, 90, 125, 240);
    } else {
        SDL_SetRenderDrawColor(renderer, 45, 45, 55, 240);
    }
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
    SDL_RenderRect(renderer, &rect);
    SDL_RenderDebugText(renderer, rect.x + 10.0f, rect.y + 9.0f, label);
}

void drawHoveredTileOutline(App& app) {
    if (!isHoverValid(app)) {
        return;
    }

    const int col = app.mapCreator.hoveredTile.x;
    const int row = app.mapCreator.hoveredTile.y;

    const SDL_FPoint screenPos = worldToScreen(
        static_cast<float>(col),
        static_cast<float>(row),
        app.mapCreator.camera.x,
        app.mapCreator.camera.y
    );

    const float centerX = std::round(screenPos.x + WINDOW_WIDTH * 0.5f);
    const float centerY = std::round(screenPos.y + WINDOW_HEIGHT * 0.5f);

    SDL_FPoint top = {centerX, centerY - TILE_HEIGHT * 0.5f};
    SDL_FPoint right = {centerX + TILE_WIDTH * 0.5f, centerY};
    SDL_FPoint bottom = {centerX, centerY + TILE_HEIGHT * 0.5f};
    SDL_FPoint left = {centerX - TILE_WIDTH * 0.5f, centerY};

    SDL_SetRenderDrawColor(app.renderer, 255, 220, 80, 255);
    SDL_RenderLine(app.renderer, top.x, top.y, right.x, right.y);
    SDL_RenderLine(app.renderer, right.x, right.y, bottom.x, bottom.y);
    SDL_RenderLine(app.renderer, bottom.x, bottom.y, left.x, left.y);
    SDL_RenderLine(app.renderer, left.x, left.y, top.x, top.y);
}

void clampPaletteState(App& app) {
    app.mapCreator.palettePage = std::clamp(app.mapCreator.palettePage, 0, maxPalettePage());
    if (!isTileTypeValid(app.mapCreator.selectedTileType)) {
        app.mapCreator.selectedTileType = g_palette.empty() ? 0 : 0;
    }
}

} // namespace

namespace map_creator_system {

void initialize(App& app) {
    app.mapCreator.enabled = MAP_CREATOR;
    if (!app.mapCreator.enabled) {
        return;
    }

    app.mapCreator.paletteOpen = true;
    app.mapCreator.selectedTileType = 0;
    app.mapCreator.palettePage = 0;
    app.mapCreator.camera = {MAP_COLS * 0.5f, MAP_ROWS * 0.5f};
    app.mapCreator.hoveredTile = {-1, -1};
    app.mapCreator.statusText.clear();
    app.mapCreator.statusUntilTicks = 0;

    loadFromSourceOrScratch(app);
    clampPaletteState(app);
}

void handleEvent(App& app, const SDL_Event& event) {
    if (!app.mapCreator.enabled) {
        return;
    }

    if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.key == SDLK_TAB) {
            app.mapCreator.paletteOpen = !app.mapCreator.paletteOpen;
            return;
        }
        if (event.key.key == SDLK_ESCAPE && app.mapCreator.paletteOpen) {
            app.mapCreator.paletteOpen = false;
            return;
        }

        if (event.key.key >= SDLK_1 && event.key.key <= SDLK_9 && app.mapCreator.paletteOpen) {
            const int digitIndex = static_cast<int>(event.key.key - SDLK_1);
            const int candidate = app.mapCreator.palettePage * kPaletteItemsPerPage + digitIndex;
            if (isTileTypeValid(candidate)) {
                app.mapCreator.selectedTileType = candidate;
                app.mapCreator.paletteOpen = false;
            }
            return;
        }
    }

    if (event.type == SDL_EVENT_MOUSE_WHEEL && app.mapCreator.paletteOpen) {
        if (event.wheel.y > 0.0f) {
            app.mapCreator.palettePage = std::max(0, app.mapCreator.palettePage - 1);
        } else if (event.wheel.y < 0.0f) {
            app.mapCreator.palettePage = std::min(maxPalettePage(), app.mapCreator.palettePage + 1);
        }
        return;
    }

    if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN) {
        return;
    }

    const float mouseX = event.button.x;
    const float mouseY = event.button.y;

    if (event.button.button == SDL_BUTTON_LEFT) {
        if (pointInRect(mouseX, mouseY, kExportButtonRect)) {
            exportMap(app);
            return;
        }
        if (pointInRect(mouseX, mouseY, kPaletteButtonRect)) {
            app.mapCreator.paletteOpen = !app.mapCreator.paletteOpen;
            return;
        }
        if (app.mapCreator.paletteOpen) {
            handlePaletteClick(app, mouseX, mouseY);
            return;
        }

        paintHoveredTile(app, app.mapCreator.selectedTileType);
    } else if (event.button.button == SDL_BUTTON_RIGHT) {
        if (!app.mapCreator.paletteOpen) {
            eraseHoveredTile(app);
        }
    }
}

void update(App& app, float deltaTime) {
    if (!app.mapCreator.enabled) {
        return;
    }

    clampPaletteState(app);

    const bool* keys = SDL_GetKeyboardState(nullptr);
    float dx = 0.0f;
    float dy = 0.0f;

    if (keys[SDL_SCANCODE_W]) { dx -= 1.0f; dy -= 1.0f; }
    if (keys[SDL_SCANCODE_S]) { dx += 1.0f; dy += 1.0f; }
    if (keys[SDL_SCANCODE_A]) { dx -= 1.0f; dy += 1.0f; }
    if (keys[SDL_SCANCODE_D]) { dx += 1.0f; dy -= 1.0f; }

    if (dx != 0.0f || dy != 0.0f) {
        const float len = std::sqrt(dx * dx + dy * dy);
        dx /= len;
        dy /= len;
        app.mapCreator.camera.x += dx * kCameraSpeedTilesPerSecond * deltaTime;
        app.mapCreator.camera.y += dy * kCameraSpeedTilesPerSecond * deltaTime;
    }

    updateHoveredTile(app);

    float mouseX = 0.0f;
    float mouseY = 0.0f;
    const SDL_MouseButtonFlags mouseState = SDL_GetMouseState(&mouseX, &mouseY);
    const bool overUi = pointInRect(mouseX, mouseY, kExportButtonRect) ||
        pointInRect(mouseX, mouseY, kPaletteButtonRect);

    if (!app.mapCreator.paletteOpen && !overUi) {
        if (mouseState & SDL_BUTTON_LMASK) {
            paintHoveredTile(app, app.mapCreator.selectedTileType);
        } else if (mouseState & SDL_BUTTON_RMASK) {
            eraseHoveredTile(app);
        }
    }
}

void renderOverlay(App& app) {
    if (!app.mapCreator.enabled) {
        return;
    }

    drawHoveredTileOutline(app);

    drawButton(app.renderer, kExportButtonRect, "Export", false);
    drawButton(app.renderer, kPaletteButtonRect, "Tiles (TAB)", app.mapCreator.paletteOpen);

    const int selected = app.mapCreator.selectedTileType;
    SDL_RenderDebugTextFormat(
        app.renderer,
        12.0f,
        52.0f,
        "Selected tile: %d of %d. LMB paint, RMB erase, WASD camera.",
        selected,
        static_cast<int>(g_palette.size())
    );

    if (isTileTypeValid(selected)) {
        SDL_RenderDebugTextFormat(
            app.renderer,
            12.0f,
            72.0f,
            "Selected asset: %s",
            g_palette[static_cast<size_t>(selected)].relativePath.c_str()
        );
    }

    const Uint64 now = SDL_GetTicks();
    if (!app.mapCreator.statusText.empty() && app.mapCreator.statusUntilTicks > now) {
        SDL_RenderDebugText(app.renderer, 12.0f, 92.0f, app.mapCreator.statusText.c_str());
    }

    if (!app.mapCreator.paletteOpen) {
        return;
    }

    SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 130);
    SDL_FRect dimRect = {0.0f, 0.0f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};
    SDL_RenderFillRect(app.renderer, &dimRect);

    const SDL_FRect modal = centeredModalRect();
    SDL_SetRenderDrawColor(app.renderer, 32, 32, 40, 240);
    SDL_RenderFillRect(app.renderer, &modal);
    SDL_SetRenderDrawColor(app.renderer, 220, 220, 220, 255);
    SDL_RenderRect(app.renderer, &modal);

    SDL_RenderDebugText(app.renderer, modal.x + 16.0f, modal.y + 16.0f, "Tile Picker (images/environment/*.png)");

    const int page = app.mapCreator.palettePage;
    const int maxPage = maxPalettePage();
    SDL_RenderDebugTextFormat(
        app.renderer,
        modal.x + 16.0f,
        modal.y + 34.0f,
        "Page %d/%d (mouse wheel or Prev/Next)",
        page + 1,
        maxPage + 1
    );

    const std::vector<PaletteButton> buttons = buildPaletteButtons(modal, page);
    for (const auto& button : buttons) {
        SDL_SetRenderDrawColor(app.renderer, 80, 80, 90, 255);
        SDL_RenderFillRect(app.renderer, &button.rect);

        SDL_Texture* texture = getTextureForTileType(button.tileType);
        if (texture) {
            SDL_RenderTexture(app.renderer, texture, nullptr, &button.rect);
        } else {
            SDL_SetRenderDrawColor(app.renderer, 130, 40, 40, 255);
            SDL_RenderLine(
                app.renderer,
                button.rect.x,
                button.rect.y,
                button.rect.x + button.rect.w,
                button.rect.y + button.rect.h
            );
            SDL_RenderLine(
                app.renderer,
                button.rect.x + button.rect.w,
                button.rect.y,
                button.rect.x,
                button.rect.y + button.rect.h
            );
        }

        if (button.tileType == app.mapCreator.selectedTileType) {
            SDL_SetRenderDrawColor(app.renderer, 255, 220, 80, 255);
        } else {
            SDL_SetRenderDrawColor(app.renderer, 200, 200, 200, 255);
        }
        SDL_RenderRect(app.renderer, &button.rect);
        SDL_RenderDebugTextFormat(
            app.renderer,
            button.rect.x + 4.0f,
            button.rect.y + 4.0f,
            "%d",
            button.tileType
        );
    }

    drawButton(app.renderer, prevButtonRect(modal), "Prev", page > 0);
    drawButton(app.renderer, nextButtonRect(modal), "Next", page < maxPage);
}

void shutdown(App& app) {
    (void)app;
    destroyPaletteTextures();
}

SDL_Texture* getTextureForTileType(int tileType) {
    if (!isTileTypeValid(tileType)) {
        return nullptr;
    }
    return g_palette[static_cast<size_t>(tileType)].texture;
}

int getTilePaletteCount() {
    return static_cast<int>(g_palette.size());
}

} // namespace map_creator_system
