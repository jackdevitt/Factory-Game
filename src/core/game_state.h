// File: src/core/game_state.h
#pragma once

#include <SDL3/SDL.h>
#include "entities/player.h"
#include "world/map.h"
#include "world/map_snapshot.h"
#include "config.h"
#include "systems/inventory_system.h"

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

struct PlayerStateSnapshot {
    float tileX = 0.0f;
    float tileY = 0.0f;
    float targetX = 0.0f;
    float targetY = 0.0f;
    float logicalX = 0.0f;
    float logicalY = 0.0f;
    std::string animationAction;
    bool animationPlaying = false;
    float animationTimer = 0.0f;
    int frameIndex = 0;
    int animationKey = 0;
};

struct GameplaySnapshot {
    bool hasValue = false;
    map_snapshot::MapSnapshot map;
    map_snapshot::InventorySnapshot inventory;
    PlayerStateSnapshot player;
    LevelTransition transition;
    bool wasInExitZone = false;
};

struct MapCreatorState {
    bool enabled = false;
    bool paletteOpen = false;
    int selectedTileType = 0;
    int palettePage = 0;
    SDL_FPoint camera = {0.0f, 0.0f};
    SDL_Point hoveredTile = {-1, -1};
    std::string statusText;
    Uint64 statusUntilTicks = 0;
    GameplaySnapshot gameplaySnapshot;
};

namespace game_state {
    inline SDL_Window* window = nullptr;
    inline SDL_Renderer* renderer = nullptr;

    inline bool running = true;
    inline bool paused = false;

    inline Player* player = nullptr;
    inline Map map;
    inline LevelTransition transition;
    inline Inventory inventory{INVENTORY_CAPACITY};
    inline MapCreatorState mapCreator;
    inline bool wasInExitZone = false;

    inline std::unordered_map<std::string, SDL_Keycode> keySettings;
}
