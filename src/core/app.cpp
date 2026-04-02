// File: src/core/app.cpp
// Purpose: SDL initialization and shutdown routines.

#include <SDL3/SDL_image.h>

#include "core/app.h"

#include "assets/asset_manager.h"
#include "core/config.h"
#include "levels/level_registry.h"

// Purpose: Initialize SDL, create the window/renderer, and load game content.
// Params: app - app state to initialize.
// Returns: true when initialization succeeds, false otherwise.
bool init(App& app) {
    // Start SDL video subsystem.
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return false;
    }

    // Create the main window.
    app.window = SDL_CreateWindow("2.5D Factory Builder Prototype", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_FULLSCREEN);
    if (!app.window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }
    SDL_GetWindowSize(app.window, &WINDOW_WIDTH, &WINDOW_WIDTH);

    // Create the renderer used for all drawing.
    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    SDL_SetRenderVSync(app.renderer, 1);
    if (!app.renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }

    // Build the initial level layout.
    const LevelDefinition& level = getDefaultLevel();
    level.build(app.map);
    app.player.worldX = app.map.playerSpawn.x;
    app.player.worldY = app.map.playerSpawn.y;
    app.player.moving = false;
    resetPlayerAnimation(app.player);
    
    app.sprites = {
        
        //PLAYER
        {"Man", allocateSpriteSheet("player/Man.png", PLAYER_FRAME_COUNT, PLAYER_FRAME_COUNT, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Man_up", allocateSpriteSheet("player/Man_up.png", PLAYER_FRAME_COUNT, PLAYER_FRAME_COUNT, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Man_down", allocateSpriteSheet("player/Man_down.png", PLAYER_FRAME_COUNT, PLAYER_FRAME_COUNT, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        
        //ROCKS
        {"Rock_1", allocateSpriteSheet("environment/objects/Rock1(1x1).png", 1, 1, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid)},
        {"Rock_2", allocateSpriteSheet("environment/objects/Rock2(1x1).png", 1, 1, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid)},
        {"Rock_3", allocateSpriteSheet("environment/objects/Rock3(1x1).png", 1, 1, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid)},

        //TILES
        {"Tile_1", allocateSpriteSheet("environment/tiles/tile1.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Tile_2", allocateSpriteSheet("environment/tiles/tile2.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Tile_3", allocateSpriteSheet("environment/tiles/tile3.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Tile_4", allocateSpriteSheet("environment/tiles/tile4.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Tile_5", allocateSpriteSheet("environment/tiles/tile5.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        {"Tile_6", allocateSpriteSheet("environment/tiles/tile6.png", 1, 1, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None)},
        
        //PLACEHOLDERS
        {"Placeholder_1x2", allocateSpriteSheet("placeholders/1x2pHolder(1x2).png", 1, 1, {18.0f, 0.5f}, {1.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid)},
        {"Placeholder_2x2", allocateSpriteSheet("placeholders/2x2TestCube.png", 1, 1, {0.0f, 0.0f}, {2.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid)}
    };

    // Load textures and other assets.
    if (!loadAssets(app)) {
        return false;
    }

    return true;
}

// Purpose: Release resources and shut down SDL.
// Params: app - app state to release.
void cleanup(App& app) {
    // Free textures and game assets.
    unloadAssets(app);

    // Release SDL renderer and window.
    if (app.renderer) {
        SDL_DestroyRenderer(app.renderer);
        app.renderer = nullptr;
    }

    if (app.window) {
        SDL_DestroyWindow(app.window);
        app.window = nullptr;
    }

    // Shut down SDL systems.
    SDL_Quit();
}
