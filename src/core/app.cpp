// File: src/core/app.cpp
// Purpose: SDL initialization and shutdown routines.

#include <SDL3/SDL_image.h>

#include "core/app.h"

#include "assets/sprite_registry.h"
#include "core/config.h"
#include "levels/level_registry.h"
#include "systems/map_creator_system.h"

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
    SDL_GetWindowSize(app.window, &WINDOW_WIDTH, &WINDOW_HEIGHT);

    // Create the renderer used for all drawing.
    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    SDL_SetRenderVSync(app.renderer, 1);
    if (!app.renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }

    registerEvents();

    sprite_registry::setRenderer(app.renderer);

    if (!sprite_registry::loadAssets()) {
        return false;
    }

    app.player = new Player();

    if (MAP_CREATOR) {
        map_creator_system::initialize(app);
        app.player->tileX = app.mapCreator.camera.x;
        app.player->tileY = app.mapCreator.camera.y;
        app.player->targetX = app.mapCreator.camera.x;
        app.player->targetY = app.mapCreator.camera.y;
    } else {
        // Build the initial level layout.
        const LevelDefinition& level = getDefaultLevel();
        level.build(app.map);
        app.player->tileX = app.map.playerSpawn.x;
        app.player->tileY = app.map.playerSpawn.y;
        app.player->targetX = app.map.playerSpawn.x;
        app.player->targetY = app.map.playerSpawn.y;
    }
    app.player->calculateDepth();
    return true;
}

void registerEvents() {
    //REGISTER ALL EVENTS HERE
}


// Purpose: Release resources and shut down SDL.
// Params: app - app state to release.
void cleanup(App& app) {
    map_creator_system::shutdown(app);
    app.map.clearTilePaletteTextures();

    // Free textures and game assets.
    sprite_registry::unloadAssets();

    // Release SDL renderer and window.
    if (app.renderer) {
        SDL_DestroyRenderer(app.renderer);
        app.renderer = nullptr;
    }

    if (app.window) {
        SDL_DestroyWindow(app.window);
        app.window = nullptr;
    }

    delete app.player;

    // Shut down SDL systems.
    SDL_Quit();
}
