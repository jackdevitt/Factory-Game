// File: src/core/app.h
// Purpose: Central application state and lifecycle entry points.

#pragma once

#include <SDL3/SDL.h>

#include "entities/player.h"
#include "assets/sprite_sheet.h"
#include "world/map.h"

#include <unordered_map>
#include <string>

enum class LevelTransitionPhase {
    None,
    FadeOut,
    FadeIn
};

enum class LevelEntrySide {
    Unknown,
    Left,
    Right,
    Up,
    Down
};

struct LevelTransition {
    LevelTransitionPhase phase = LevelTransitionPhase::None;
    float timer = 0.0f;
    float duration = 0.35f;
    std::string targetLevelId;
    LevelEntrySide entrySide = LevelEntrySide::Unknown;
};

// Purpose: Holds long-lived SDL handles and game state.
struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    bool running = true;

    Player player;
    Map map;
    LevelTransition transition;
    bool wasInExitZone = false;

    std::unordered_map<std::string, SpriteSheet> sprites;
};

// Purpose: Initialize SDL, core systems, and game state.
// Params: app - app state to initialize.
// Returns: true when initialization succeeds, false otherwise.
bool init(App& app);

// Purpose: Tear down app resources and SDL state.
// Params: app - app state to release.
void cleanup(App& app);
