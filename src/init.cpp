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

// Tile size for isometric rendering
const float TILE_WIDTH = 64.0f;
const float TILE_HEIGHT = 32.0f;

// ----------------------------------------------------
// App state
// ----------------------------------------------------
struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool running = true;

    // Player world position (in cartesian world space)
    float playerWorldX = 5.0f;
    float playerWorldY = 5.0f;

    // Simple tile map heights/types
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

SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY);
void drawFilledDiamond(SDL_Renderer* renderer, float centerX, float centerY, float width, float height);
void createMap(App& app);

// ----------------------------------------------------
// Main
// ----------------------------------------------------
int main(int argc, char* argv[]) {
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

    createMap(app);

    return true;
}

// ----------------------------------------------------
// Input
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
    (void)deltaTime;

    // Clamp player within map bounds
    if (app.playerWorldX < 0.0f) app.playerWorldX = 0.0f;
    if (app.playerWorldY < 0.0f) app.playerWorldY = 0.0f;
    if (app.playerWorldX > MAP_COLS - 1) app.playerWorldX = MAP_COLS - 1;
    if (app.playerWorldY > MAP_ROWS - 1) app.playerWorldY = MAP_ROWS - 1;
}

// ----------------------------------------------------
// Render
// ----------------------------------------------------
void render(App& app) {
    SDL_SetRenderDrawColor(app.renderer, 18, 18, 24, 255);
    SDL_RenderClear(app.renderer);

    // Camera follows player, so player stays centered
    float cameraX = app.playerWorldX;
    float cameraY = app.playerWorldY;

    // Draw map
    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(col),
                static_cast<float>(row),
                cameraX,
                cameraY
            );

            float centerX = screenPos.x + WINDOW_WIDTH / 2.0f;
            float centerY = screenPos.y + WINDOW_HEIGHT / 2.0f;

            int tileType = app.map[row][col];

            if (tileType == 0) {
                SDL_SetRenderDrawColor(app.renderer, 70, 70, 85, 255);
            } else if (tileType == 1) {
                SDL_SetRenderDrawColor(app.renderer, 90, 110, 140, 255);
            } else {
                SDL_SetRenderDrawColor(app.renderer, 110, 90, 120, 255);
            }

            drawFilledDiamond(app.renderer, centerX, centerY, TILE_WIDTH, TILE_HEIGHT);

            // Outline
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

    // Draw player locked to center of screen
    SDL_FRect playerRect;
    playerRect.w = 24.0f;
    playerRect.h = 40.0f;
    playerRect.x = WINDOW_WIDTH / 2.0f - playerRect.w / 2.0f;
    playerRect.y = WINDOW_HEIGHT / 2.0f - playerRect.h / 2.0f - 20.0f;

    SDL_SetRenderDrawColor(app.renderer, 220, 40, 40, 255);
    SDL_RenderFillRect(app.renderer, &playerRect);

    SDL_RenderPresent(app.renderer);
}

// ----------------------------------------------------
// Cleanup
// ----------------------------------------------------
void cleanup(App& app) {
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
SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY) {
    // Convert world position to camera-relative position
    float relX = worldX - cameraX;
    float relY = worldY - cameraY;

    // Isometric transform
    SDL_FPoint point;
    point.x = (relX - relY) * (TILE_WIDTH / 2.0f);
    point.y = (relX + relY) * (TILE_HEIGHT / 2.0f);
    return point;
}

void drawFilledDiamond(SDL_Renderer* renderer, float centerX, float centerY, float width, float height) {
    float halfW = width / 2.0f;
    float halfH = height / 2.0f;

    for (int y = static_cast<int>(-halfH); y <= static_cast<int>(halfH); ++y) {
        float t = 1.0f - std::fabs(static_cast<float>(y)) / halfH;
        float lineHalfWidth = halfW * t;

        SDL_RenderLine(
            renderer,
            centerX - lineHalfWidth, centerY + y,
            centerX + lineHalfWidth, centerY + y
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