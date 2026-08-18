// File: src/systems/map_creator_system.cpp
// Purpose: Debug in-game tile map painting and export workflow.

#include "systems/map_creator_system.h"

#include "assets/sprite/sprite_registry.h"
#include "core/config.h"
#include "core/game_state.h"
#include "levels/map_text_io.h"
#include "math/iso_math.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

namespace {

struct PaletteEntry {
    std::string spriteKey;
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

MapCreatorState& creator() {
    return game_state::mapCreator;
}

bool pointInRect(float x, float y, const SDL_FRect& rect) {
    return x >= rect.x &&
        x <= (rect.x + rect.w) &&
        y >= rect.y &&
        y <= (rect.y + rect.h);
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

void resetUiState() {
    creator().paletteOpen = true;
    creator().selectedTileType = 0;
    creator().palettePage = 0;
    creator().camera = {MAP_COLS * 0.5f, MAP_ROWS * 0.5f};
    creator().hoveredTile = {-1, -1};
    creator().statusText.clear();
    creator().statusUntilTicks = 0;
}

PlayerStateSnapshot capturePlayerState() {
    PlayerStateSnapshot snapshot;
    if (!game_state::player) {
        return snapshot;
    }

    snapshot.tileX = game_state::player->tileX;
    snapshot.tileY = game_state::player->tileY;
    snapshot.targetX = game_state::player->targetX;
    snapshot.targetY = game_state::player->targetY;
    snapshot.logicalX = game_state::player->logicalX;
    snapshot.logicalY = game_state::player->logicalY;

    if (game_state::player->anim) {
        snapshot.animationAction = game_state::player->anim->currentAction;
        snapshot.animationPlaying = game_state::player->anim->play;
        snapshot.animationTimer = game_state::player->anim->animationTimer;
    }

    if (game_state::player->sprite) {
        snapshot.frameIndex = game_state::player->sprite->frameIndex;
        snapshot.animationKey = game_state::player->sprite->animationKey;
    }

    return snapshot;
}

void restorePlayerState(const PlayerStateSnapshot& snapshot) {
    if (!game_state::player) {
        return;
    }

    game_state::player->tileX = snapshot.tileX;
    game_state::player->tileY = snapshot.tileY;
    game_state::player->targetX = snapshot.targetX;
    game_state::player->targetY = snapshot.targetY;
    game_state::player->logicalX = snapshot.logicalX;
    game_state::player->logicalY = snapshot.logicalY;

    if (game_state::player->anim) {
        if (!snapshot.animationAction.empty()) {
            game_state::player->anim->setAction(snapshot.animationAction);
        }
        game_state::player->anim->play = snapshot.animationPlaying;
        game_state::player->anim->animationTimer = snapshot.animationTimer;
    }

    if (game_state::player->sprite) {
        game_state::player->sprite->frameIndex = snapshot.frameIndex;
        game_state::player->sprite->animationKey = snapshot.animationKey;
    }

    game_state::player->calculateDepth();
}

void captureGameplaySnapshot() {
    creator().gameplaySnapshot.map = map_snapshot::captureMap(game_state::map);
    creator().gameplaySnapshot.inventory = map_snapshot::captureInventory(game_state::inventory);
    creator().gameplaySnapshot.player = capturePlayerState();
    creator().gameplaySnapshot.transition = game_state::transition;
    creator().gameplaySnapshot.wasInExitZone = game_state::wasInExitZone;
    creator().gameplaySnapshot.hasValue = true;
}

void restoreGameplaySnapshot() {
    if (!creator().gameplaySnapshot.hasValue) {
        return;
    }

    map_snapshot::restoreMap(game_state::map, creator().gameplaySnapshot.map);
    map_snapshot::restoreInventory(game_state::inventory, creator().gameplaySnapshot.inventory);
    restorePlayerState(creator().gameplaySnapshot.player);
    game_state::transition = creator().gameplaySnapshot.transition;
    game_state::wasInExitZone = creator().gameplaySnapshot.wasInExitZone;
    creator().gameplaySnapshot.hasValue = false;
}

void updateHoveredTile() {
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    SDL_GetMouseState(&mouseX, &mouseY);

    const SDL_FPoint world = screenToWorld(mouseX, mouseY, creator().camera.x, creator().camera.y);
    const int col = static_cast<int>(std::floor(world.x + 0.5f));
    const int row = static_cast<int>(std::floor(world.y + 0.5f));

    if (row < 0 || row >= static_cast<int>(game_state::map.tiles.size())) {
        creator().hoveredTile = {-1, -1};
        return;
    }
    if (col < 0 || col >= static_cast<int>(game_state::map.tiles[static_cast<size_t>(row)].size())) {
        creator().hoveredTile = {-1, -1};
        return;
    }

    creator().hoveredTile = {col, row};
}

void setStatus(const std::string& text, Uint64 durationMs = 3000) {
    creator().statusText = text;
    creator().statusUntilTicks = SDL_GetTicks() + durationMs;
}

bool isHoverValid() {
    const int col = creator().hoveredTile.x;
    const int row = creator().hoveredTile.y;
    if (row < 0 || row >= static_cast<int>(game_state::map.tiles.size())) {
        return false;
    }
    if (col < 0 || col >= static_cast<int>(game_state::map.tiles[static_cast<size_t>(row)].size())) {
        return false;
    }
    return true;
}

bool isTileTypeValid(int tileType) {
    return tileType >= 0 && tileType < static_cast<int>(g_palette.size());
}

void paintHoveredTile(int tileType) {
    if (!isHoverValid() || !isTileTypeValid(tileType)) {
        return;
    }

    const int col = creator().hoveredTile.x;
    const int row = creator().hoveredTile.y;
    game_state::map.tiles[static_cast<size_t>(row)][static_cast<size_t>(col)] = tileType;
}

void eraseHoveredTile() {
    if (!isHoverValid()) {
        return;
    }

    const int col = creator().hoveredTile.x;
    const int row = creator().hoveredTile.y;
    game_state::map.tiles[static_cast<size_t>(row)][static_cast<size_t>(col)] = VOID_TILE;
}

std::string resolveExportPath() {
    std::filesystem::path root = std::filesystem::current_path();

    const char* basePathRaw = SDL_GetBasePath();
    if (basePathRaw && *basePathRaw) {
        std::filesystem::path basePath = std::filesystem::path(basePathRaw).lexically_normal();

        // Binaries are emitted to <repo>/output, so its parent is the repo root.
        if (!basePath.empty() && basePath.filename() == "output") {
            root = basePath.parent_path();
        } else {
            root = basePath;
        }
    }

    return (root / MAP_CREATOR_EXPORT_FILE).string();
}

void destroyPaletteTextures() {
    g_palette.clear();
}

bool rebuildPalette(std::string& errorOut) {
    destroyPaletteTextures();

    const std::vector<std::string>& keys = sprite_registry::getEnvironmentTileKeys();
    if (keys.empty()) {
        errorOut = "No environment sprites registered in sprite_registry.";
        return false;
    }

    g_palette.reserve(keys.size());
    for (const auto& key : keys) {
        g_palette.push_back({key});
    }

    return true;
}

void exportMap() {
    std::string error;
    const std::string outputPath = resolveExportPath();
    if (!map_text_io::writeMapFileFromDense(outputPath, game_state::map.tiles, VOID_TILE, error)) {
        setStatus("Export failed: " + error, 5000);
        SDL_Log("MapCreator export failed: %s", error.c_str());
        return;
    }

    setStatus("Exported: " + outputPath, 5000);
    SDL_Log("MapCreator export wrote: %s", outputPath.c_str());
}

void loadFromSourceOrScratch() {
    game_state::map.clearItems();
    game_state::map.tiles.assign(MAP_ROWS, std::vector<int>(MAP_COLS, VOID_TILE));
    game_state::map.levelId = "map_creator";
    game_state::map.playerSpawn = {MAP_COLS * 0.5f, MAP_ROWS * 0.5f};
    game_state::map.exitTargetLevelId.clear();
    game_state::map.exitZoneStartCol = -1;
    game_state::map.exitZoneEndCol = -1;
    game_state::map.exitZoneStartRow = -1;
    game_state::map.exitZoneEndRow = -1;

    const std::string sourcePath = MAP_CREATOR_SOURCE_MAP;
    if (!sourcePath.empty()) {
        std::string error;
        if (!map_text_io::loadTilesFromFile(sourcePath, MAP_ROWS, MAP_COLS, game_state::map.tiles, error)) {
            setStatus("Source load failed, using scratch map.", 5000);
            SDL_Log("MapCreator source map load failed for %s: %s", sourcePath.c_str(), error.c_str());
        } else {
            setStatus("MapCreator source map loaded: " + sourcePath, 5000);
        }
    } else {
        setStatus("MapCreator scratch map loaded.");
    }
}

void handlePaletteClick(float mouseX, float mouseY) {
    const SDL_FRect modal = centeredModalRect();

    const SDL_FRect prevRect = prevButtonRect(modal);
    const SDL_FRect nextRect = nextButtonRect(modal);
    if (pointInRect(mouseX, mouseY, prevRect)) {
        creator().palettePage = std::max(0, creator().palettePage - 1);
        return;
    }
    if (pointInRect(mouseX, mouseY, nextRect)) {
        creator().palettePage = std::min(maxPalettePage(), creator().palettePage + 1);
        return;
    }

    const std::vector<PaletteButton> buttons = buildPaletteButtons(modal, creator().palettePage);
    for (const auto& button : buttons) {
        if (pointInRect(mouseX, mouseY, button.rect)) {
            creator().selectedTileType = button.tileType;
            creator().paletteOpen = false;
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

void drawHoveredTileOutline() {
    if (!isHoverValid()) {
        return;
    }

    const int col = creator().hoveredTile.x;
    const int row = creator().hoveredTile.y;

    const SDL_FPoint screenPos = worldToScreen(
        static_cast<float>(col),
        static_cast<float>(row),
        creator().camera.x,
        creator().camera.y
    );

    const float centerX = std::round(screenPos.x + WINDOW_WIDTH * 0.5f);
    const float centerY = std::round(screenPos.y + WINDOW_HEIGHT * 0.5f);

    SDL_FPoint top = {centerX, centerY - TILE_HEIGHT * 0.5f};
    SDL_FPoint right = {centerX + TILE_WIDTH * 0.5f, centerY};
    SDL_FPoint bottom = {centerX, centerY + TILE_HEIGHT * 0.5f};
    SDL_FPoint left = {centerX - TILE_WIDTH * 0.5f, centerY};

    SDL_SetRenderDrawColor(game_state::renderer, 255, 220, 80, 255);
    SDL_RenderLine(game_state::renderer, top.x, top.y, right.x, right.y);
    SDL_RenderLine(game_state::renderer, right.x, right.y, bottom.x, bottom.y);
    SDL_RenderLine(game_state::renderer, bottom.x, bottom.y, left.x, left.y);
    SDL_RenderLine(game_state::renderer, left.x, left.y, top.x, top.y);
}

void clampPaletteState() {
    creator().palettePage = std::clamp(creator().palettePage, 0, maxPalettePage());
    if (!isTileTypeValid(creator().selectedTileType)) {
        creator().selectedTileType = 0;
    }
}

} // namespace

namespace map_creator_system {

void initialize() {
    creator().enabled = false;
    creator().gameplaySnapshot.hasValue = false;
    resetUiState();

    std::string paletteBuildError;
    if (!rebuildPalette(paletteBuildError)) {
        SDL_Log("MapCreator palette load failed: %s", paletteBuildError.c_str());
    }

    if (MAP_CREATOR) {
        enter();
    }
}

bool enter() {
    if (creator().enabled) {
        return true;
    }

    if (g_palette.empty()) {
        std::string paletteBuildError;
        if (!rebuildPalette(paletteBuildError)) {
            setStatus("Palette load failed: " + paletteBuildError, 5000);
            SDL_Log("MapCreator palette load failed: %s", paletteBuildError.c_str());
        }
    }

    captureGameplaySnapshot();
    creator().enabled = true;
    resetUiState();
    loadFromSourceOrScratch();
    clampPaletteState();
    return true;
}

void exit() {
    if (!creator().enabled) {
        return;
    }

    creator().enabled = false;
    creator().paletteOpen = false;
    creator().hoveredTile = {-1, -1};
    restoreGameplaySnapshot();
}

void handleEvent(const SDL_Event& event) {
    if (!creator().enabled) {
        return;
    }

    if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.key == SDLK_TAB) {
            creator().paletteOpen = !creator().paletteOpen;
            return;
        }
        if (event.key.key == SDLK_ESCAPE && creator().paletteOpen) {
            creator().paletteOpen = false;
            return;
        }

        if (event.key.key >= SDLK_1 && event.key.key <= SDLK_9 && creator().paletteOpen) {
            const int digitIndex = static_cast<int>(event.key.key - SDLK_1);
            const int candidate = creator().palettePage * kPaletteItemsPerPage + digitIndex;
            if (isTileTypeValid(candidate)) {
                creator().selectedTileType = candidate;
                creator().paletteOpen = false;
            }
            return;
        }
    }

    if (event.type == SDL_EVENT_MOUSE_WHEEL && creator().paletteOpen) {
        if (event.wheel.y > 0.0f) {
            creator().palettePage = std::max(0, creator().palettePage - 1);
        } else if (event.wheel.y < 0.0f) {
            creator().palettePage = std::min(maxPalettePage(), creator().palettePage + 1);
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
            exportMap();
            return;
        }
        if (pointInRect(mouseX, mouseY, kPaletteButtonRect)) {
            creator().paletteOpen = !creator().paletteOpen;
            return;
        }
        if (creator().paletteOpen) {
            handlePaletteClick(mouseX, mouseY);
            return;
        }

        paintHoveredTile(creator().selectedTileType);
    } else if (event.button.button == SDL_BUTTON_RIGHT) {
        if (!creator().paletteOpen) {
            eraseHoveredTile();
        }
    }
}

void update(float deltaTime) {
    if (!creator().enabled) {
        return;
    }

    clampPaletteState();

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
        creator().camera.x += dx * kCameraSpeedTilesPerSecond * deltaTime;
        creator().camera.y += dy * kCameraSpeedTilesPerSecond * deltaTime;
    }

    updateHoveredTile();

    float mouseX = 0.0f;
    float mouseY = 0.0f;
    const SDL_MouseButtonFlags mouseState = SDL_GetMouseState(&mouseX, &mouseY);
    const bool overUi = pointInRect(mouseX, mouseY, kExportButtonRect) ||
        pointInRect(mouseX, mouseY, kPaletteButtonRect);

    if (!creator().paletteOpen && !overUi) {
        if (mouseState & SDL_BUTTON_LMASK) {
            paintHoveredTile(creator().selectedTileType);
        } else if (mouseState & SDL_BUTTON_RMASK) {
            eraseHoveredTile();
        }
    }
}

void renderOverlay() {
    if (!creator().enabled) {
        return;
    }

    drawHoveredTileOutline();

    drawButton(game_state::renderer, kExportButtonRect, "Export", false);
    drawButton(game_state::renderer, kPaletteButtonRect, "Tiles (TAB)", creator().paletteOpen);

    const int selected = creator().selectedTileType;
    SDL_RenderDebugTextFormat(
        game_state::renderer,
        12.0f,
        52.0f,
        "Selected tile: %d of %d. LMB paint, RMB erase, WASD camera.",
        selected,
        static_cast<int>(g_palette.size())
    );

    if (isTileTypeValid(selected)) {
        SDL_RenderDebugTextFormat(
            game_state::renderer,
            12.0f,
            72.0f,
            "Selected asset: %s",
            g_palette[static_cast<size_t>(selected)].spriteKey.c_str()
        );
    }

    const Uint64 now = SDL_GetTicks();
    if (!creator().statusText.empty() && creator().statusUntilTicks > now) {
        SDL_RenderDebugText(game_state::renderer, 12.0f, 92.0f, creator().statusText.c_str());
    }

    if (!creator().paletteOpen) {
        return;
    }

    SDL_SetRenderDrawBlendMode(game_state::renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(game_state::renderer, 0, 0, 0, 130);
    SDL_FRect dimRect = {0.0f, 0.0f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};
    SDL_RenderFillRect(game_state::renderer, &dimRect);

    const SDL_FRect modal = centeredModalRect();
    SDL_SetRenderDrawColor(game_state::renderer, 32, 32, 40, 240);
    SDL_RenderFillRect(game_state::renderer, &modal);
    SDL_SetRenderDrawColor(game_state::renderer, 220, 220, 220, 255);
    SDL_RenderRect(game_state::renderer, &modal);

    SDL_RenderDebugText(game_state::renderer, modal.x + 16.0f, modal.y + 16.0f, "Tile Picker (sprite_registry environment keys)");

    const int page = creator().palettePage;
    const int maxPage = maxPalettePage();
    SDL_RenderDebugTextFormat(
        game_state::renderer,
        modal.x + 16.0f,
        modal.y + 34.0f,
        "Page %d/%d (mouse wheel or Prev/Next)",
        page + 1,
        maxPage + 1
    );

    const std::vector<PaletteButton> buttons = buildPaletteButtons(modal, page);
    for (const auto& button : buttons) {
        SDL_SetRenderDrawColor(game_state::renderer, 80, 80, 90, 255);
        SDL_RenderFillRect(game_state::renderer, &button.rect);

        SDL_Texture* texture = getTextureForTileType(button.tileType);
        if (texture) {
            SDL_RenderTexture(game_state::renderer, texture, nullptr, &button.rect);
        } else {
            SDL_SetRenderDrawColor(game_state::renderer, 130, 40, 40, 255);
            SDL_RenderLine(
                game_state::renderer,
                button.rect.x,
                button.rect.y,
                button.rect.x + button.rect.w,
                button.rect.y + button.rect.h
            );
            SDL_RenderLine(
                game_state::renderer,
                button.rect.x + button.rect.w,
                button.rect.y,
                button.rect.x,
                button.rect.y + button.rect.h
            );
        }

        if (button.tileType == creator().selectedTileType) {
            SDL_SetRenderDrawColor(game_state::renderer, 255, 220, 80, 255);
        } else {
            SDL_SetRenderDrawColor(game_state::renderer, 200, 200, 200, 255);
        }
        SDL_RenderRect(game_state::renderer, &button.rect);
        SDL_RenderDebugTextFormat(
            game_state::renderer,
            button.rect.x + 4.0f,
            button.rect.y + 4.0f,
            "%d",
            button.tileType
        );
    }

    drawButton(game_state::renderer, prevButtonRect(modal), "Prev", page > 0);
    drawButton(game_state::renderer, nextButtonRect(modal), "Next", page < maxPage);
}

void shutdown() {
    destroyPaletteTextures();
}

SDL_Texture* getTextureForTileType(int tileType) {
    if (!isTileTypeValid(tileType)) {
        return nullptr;
    }
    return sprite_registry::getEnvironmentTileTexture(tileType);
}

int getTilePaletteCount() {
    return static_cast<int>(g_palette.size());
}

bool isEnabled() {
    return creator().enabled;
}

} // namespace map_creator_system
