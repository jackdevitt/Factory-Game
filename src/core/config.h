// File: src/core/config.h
// Purpose: Shared gameplay and rendering constants.

#pragma once

inline int WINDOW_WIDTH = 0;
inline int WINDOW_HEIGHT = 0;

inline constexpr int MAP_ROWS = 20;
inline constexpr int MAP_COLS = 20;

inline constexpr float PLAYER_SPEED = 5.0f;

inline constexpr float TILE_WIDTH = 64.0f;
inline constexpr float TILE_HEIGHT = 32.0f;

inline constexpr float PLAYER_DRAW_HEIGHT = 80.0f;

inline constexpr int INVENTORY_CAPACITY = 45;

//DEBUG MODE (Devs only)
inline constexpr bool DEBUG = false;
