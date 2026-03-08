// File: src/core/app.h
// Purpose: Central application state and lifecycle entry points.

#pragma once

#include <SDL3/SDL.h>

#include "entities/player.h"
#include "render/sprite_sheet.h"
#include "world/map.h"

// Purpose: Holds long-lived SDL handles and game state.
struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    SpriteSheet sideSheet;
    SpriteSheet upSheet;
    SpriteSheet downSheet;

    bool running = true;

    Player player;
    Map map;
};

// Purpose: Initialize SDL, core systems, and game state.
// Params: app - app state to initialize.
// Returns: true when initialization succeeds, false otherwise.
bool init(App& app);

// Purpose: Tear down app resources and SDL state.
// Params: app - app state to release.
void cleanup(App& app);
