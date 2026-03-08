#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <vector>
#include <cmath>

// ----------------------------------------------------
// Configuration
// ----------------------------------------------------
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

const int MAP_ROWS = 20;
const int MAP_COLS = 20;

const float PLAYER_SPEED = 220.0f;

const float TILE_WIDTH = 64.0f;
const float TILE_HEIGHT = 32.0f;

const int PLAYER_FRAME_COUNT = 2;
const float PLAYER_ANIMATION_SPEED = 4.0f;

// Final on-screen sprite height.
// Width is calculated automatically from the selected sheet aspect ratio.
const float PLAYER_DRAW_HEIGHT = 80.0f;

// ----------------------------------------------------
// Facing direction
// ----------------------------------------------------
enum class FacingDirection {
    Down,
    Up,
    Side
};

// ----------------------------------------------------
// Sprite sheet data
// ----------------------------------------------------
struct SpriteSheet {
    SDL_Texture* texture = nullptr;
    int textureWidth = 0;
    int textureHeight = 0;
    int frameCount = 2;
    int frameWidth = 0;
    int frameHeight = 0;
};

// ----------------------------------------------------
// App state
// ----------------------------------------------------
struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    SpriteSheet sideSheet;
    SpriteSheet upSheet;
    SpriteSheet downSheet;

    bool running = true;

    float playerWorldX = 5.0f;
    float playerWorldY = 5.0f;

    bool playerMoving = false;
    bool facingRight = true;
    FacingDirection facingDirection = FacingDirection::Down;

    int currentFrame = 0;
    float animationTimer = 0.0f;

    std::vector<std::vector<int>> map;
};

// ----------------------------------------------------
// Forward declarations
// ----------------------------------------------------
bool init(App& app);
void handleInput(App& app, float deltaTime);
void update(App& app, float deltaTime);
void render(App& app);
void cleanup(App& app);

bool loadSpriteSheet(SDL_Renderer* renderer, const char* path, int frameCount, SpriteSheet& outSheet);
void destroySpriteSheet(SpriteSheet& sheet);

SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY);
void drawFilledDiamond(SDL_Renderer* renderer, float centerX, float centerY, float width, float height);
void createMap(App& app);

// ----------------------------------------------------
// Main
// ----------------------------------------------------
int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    App app;

    if (!init(app)) {
        cleanup(app);
        return 1;
    }

    Uint64 previousTicks = SDL_GetTicks();

    while (app.running) {
        Uint64 currentTicks = SDL_GetTicks();
        float deltaTime = (currentTicks - previousTicks) / 1000.0f;
        previousTicks = currentTicks;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                app.running = false;
            }
        }

        handleInput(app, deltaTime);
        update(app, deltaTime);
        render(app);
    }

    cleanup(app);
    return 0;
}

// ----------------------------------------------------
// Initialization
// ----------------------------------------------------
bool init(App& app) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return false;
    }

    app.window = SDL_CreateWindow("2.5D Factory Builder Prototype", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (!app.window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }

    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    if (!app.renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }

    if (!loadSpriteSheet(app.renderer, "images/Man.bmp", PLAYER_FRAME_COUNT, app.sideSheet)) {
        return false;
    }

    if (!loadSpriteSheet(app.renderer, "images/Man_up.bmp", PLAYER_FRAME_COUNT, app.upSheet)) {
        return false;
    }

    if (!loadSpriteSheet(app.renderer, "images/Man_down.bmp", PLAYER_FRAME_COUNT, app.downSheet)) {
        return false;
    }

    createMap(app);
    return true;
}

// ----------------------------------------------------
// Input
// WASD = true screen-space North/South/East/West
// ----------------------------------------------------
void handleInput(App& app, float deltaTime) {
    const bool* keys = SDL_GetKeyboardState(nullptr);

    float screenMoveX = 0.0f;
    float screenMoveY = 0.0f;

    if (keys[SDL_SCANCODE_W]) screenMoveY -= 1.0f;
    if (keys[SDL_SCANCODE_S]) screenMoveY += 1.0f;
    if (keys[SDL_SCANCODE_A]) screenMoveX -= 1.0f;
    if (keys[SDL_SCANCODE_D]) screenMoveX += 1.0f;

    float length = std::sqrt(screenMoveX * screenMoveX + screenMoveY * screenMoveY);
    app.playerMoving = (length > 0.0f);

    if (app.playerMoving) {
        if (std::fabs(screenMoveY) > std::fabs(screenMoveX)) {
            if (screenMoveY < 0.0f) {
                app.facingDirection = FacingDirection::Up;
            } else if (screenMoveY > 0.0f) {
                app.facingDirection = FacingDirection::Down;
            }
        } else {
            app.facingDirection = FacingDirection::Side;

            if (screenMoveX < 0.0f) {
                app.facingRight = false;
            } else if (screenMoveX > 0.0f) {
                app.facingRight = true;
            }
        }
    }

    if (length > 0.0f) {
        screenMoveX /= length;
        screenMoveY /= length;
    }

    float worldMoveX = screenMoveX + screenMoveY;
    float worldMoveY = screenMoveY - screenMoveX;

    float worldLength = std::sqrt(worldMoveX * worldMoveX + worldMoveY * worldMoveY);
    if (worldLength > 0.0f) {
        worldMoveX /= worldLength;
        worldMoveY /= worldLength;
    }

    float moveAmount = PLAYER_SPEED * deltaTime / TILE_WIDTH;
    app.playerWorldX += worldMoveX * moveAmount;
    app.playerWorldY += worldMoveY * moveAmount;
}

// ----------------------------------------------------
// Update
// ----------------------------------------------------
void update(App& app, float deltaTime) {
    if (app.playerWorldX < 0.0f) app.playerWorldX = 0.0f;
    if (app.playerWorldY < 0.0f) app.playerWorldY = 0.0f;
    if (app.playerWorldX > MAP_COLS - 1) app.playerWorldX = static_cast<float>(MAP_COLS - 1);
    if (app.playerWorldY > MAP_ROWS - 1) app.playerWorldY = static_cast<float>(MAP_ROWS - 1);

    if (app.playerMoving) {
        app.animationTimer += deltaTime;

        const float frameDuration = 1.0f / PLAYER_ANIMATION_SPEED;
        if (app.animationTimer >= frameDuration) {
            app.animationTimer -= frameDuration;
            app.currentFrame = (app.currentFrame + 1) % PLAYER_FRAME_COUNT;
        }
    } else {
        app.currentFrame = 0;
        app.animationTimer = 0.0f;
    }
}

// ----------------------------------------------------
// Render
// ----------------------------------------------------
void render(App& app) {
    SDL_SetRenderDrawColor(app.renderer, 18, 18, 24, 255);
    SDL_RenderClear(app.renderer);

    const float cameraX = app.playerWorldX;
    const float cameraY = app.playerWorldY;

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(col),
                static_cast<float>(row),
                cameraX,
                cameraY
            );

            const float centerX = screenPos.x + WINDOW_WIDTH / 2.0f;
            const float centerY = screenPos.y + WINDOW_HEIGHT / 2.0f;

            int tileType = app.map[row][col];

            if (tileType == 0) {
                SDL_SetRenderDrawColor(app.renderer, 70, 70, 85, 255);
            } else if (tileType == 1) {
                SDL_SetRenderDrawColor(app.renderer, 90, 110, 140, 255);
            } else {
                SDL_SetRenderDrawColor(app.renderer, 110, 90, 120, 255);
            }

            drawFilledDiamond(app.renderer, centerX, centerY, TILE_WIDTH, TILE_HEIGHT);

            SDL_SetRenderDrawColor(app.renderer, 25, 25, 30, 255);
            SDL_FPoint points[5] = {
                {centerX, centerY - TILE_HEIGHT / 2.0f},
                {centerX + TILE_WIDTH / 2.0f, centerY},
                {centerX, centerY + TILE_HEIGHT / 2.0f},
                {centerX - TILE_WIDTH / 2.0f, centerY},
                {centerX, centerY - TILE_HEIGHT / 2.0f}
            };
            SDL_RenderLines(app.renderer, points, 5);
        }
    }

    const SpriteSheet* currentSheet = nullptr;
    SDL_FlipMode flip = SDL_FLIP_NONE;

    switch (app.facingDirection) {
        case FacingDirection::Up:
            currentSheet = &app.upSheet;
            break;

        case FacingDirection::Down:
            currentSheet = &app.downSheet;
            break;

        case FacingDirection::Side:
            currentSheet = &app.sideSheet;
            flip = app.facingRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            break;
    }

    if (currentSheet && currentSheet->texture) {
        SDL_FRect srcRect;
        srcRect.x = static_cast<float>(app.currentFrame * currentSheet->frameWidth);
        srcRect.y = 0.0f;
        srcRect.w = static_cast<float>(currentSheet->frameWidth);
        srcRect.h = static_cast<float>(currentSheet->frameHeight);

        const float aspect = static_cast<float>(currentSheet->frameWidth) /
                             static_cast<float>(currentSheet->frameHeight);

        SDL_FRect dstRect;
        dstRect.h = PLAYER_DRAW_HEIGHT;
        dstRect.w = PLAYER_DRAW_HEIGHT * aspect;

        dstRect.x = WINDOW_WIDTH / 2.0f - dstRect.w / 2.0f;
        dstRect.y = WINDOW_HEIGHT / 2.0f - dstRect.h + 20.0f;

        SDL_RenderTextureRotated(
            app.renderer,
            currentSheet->texture,
            &srcRect,
            &dstRect,
            0.0,
            nullptr,
            flip
        );
    }

    SDL_RenderPresent(app.renderer);
}

// ----------------------------------------------------
// Cleanup
// ----------------------------------------------------
void cleanup(App& app) {
    destroySpriteSheet(app.sideSheet);
    destroySpriteSheet(app.upSheet);
    destroySpriteSheet(app.downSheet);

    if (app.renderer) {
        SDL_DestroyRenderer(app.renderer);
        app.renderer = nullptr;
    }

    if (app.window) {
        SDL_DestroyWindow(app.window);
        app.window = nullptr;
    }

    SDL_Quit();
}

// ----------------------------------------------------
// Helpers
// ----------------------------------------------------
bool loadSpriteSheet(SDL_Renderer* renderer, const char* path, int frameCount, SpriteSheet& outSheet) {
    SDL_Surface* surface = SDL_LoadBMP(path);
    if (!surface) {
        SDL_Log("Failed to load BMP %s: %s", path, SDL_GetError());
        return false;
    }

    outSheet.textureWidth = surface->w;
    outSheet.textureHeight = surface->h;
    outSheet.frameCount = frameCount;
    outSheet.frameWidth = surface->w / frameCount;
    outSheet.frameHeight = surface->h;

    outSheet.texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (!outSheet.texture) {
        SDL_Log("Failed to create texture %s: %s", path, SDL_GetError());
        return false;
    }

    return true;
}

void destroySpriteSheet(SpriteSheet& sheet) {
    if (sheet.texture) {
        SDL_DestroyTexture(sheet.texture);
        sheet.texture = nullptr;
    }

    sheet.textureWidth = 0;
    sheet.textureHeight = 0;
    sheet.frameCount = 0;
    sheet.frameWidth = 0;
    sheet.frameHeight = 0;
}

SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY) {
    const float relX = worldX - cameraX;
    const float relY = worldY - cameraY;

    SDL_FPoint point;
    point.x = (relX - relY) * (TILE_WIDTH / 2.0f);
    point.y = (relX + relY) * (TILE_HEIGHT / 2.0f);
    return point;
}

void drawFilledDiamond(SDL_Renderer* renderer, float centerX, float centerY, float width, float height) {
    const float halfW = width / 2.0f;
    const float halfH = height / 2.0f;

    for (int y = static_cast<int>(-halfH); y <= static_cast<int>(halfH); ++y) {
        const float t = 1.0f - std::fabs(static_cast<float>(y)) / halfH;
        const float lineHalfWidth = halfW * t;

        SDL_RenderLine(
            renderer,
            centerX - lineHalfWidth, centerY + static_cast<float>(y),
            centerX + lineHalfWidth, centerY + static_cast<float>(y)
        );
    }
}

void createMap(App& app) {
    app.map.resize(MAP_ROWS, std::vector<int>(MAP_COLS, 0));

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            if ((row + col) % 7 == 0) {
                app.map[row][col] = 1;
            } else if ((row + col) % 11 == 0) {
                app.map[row][col] = 2;
            } else {
                app.map[row][col] = 0;
            }
        }
    }
}