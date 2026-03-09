// File: src/core/config.h
// Purpose: Shared gameplay and rendering constants.

#pragma once

inline constexpr int WINDOW_WIDTH = 1920;
inline constexpr int WINDOW_HEIGHT = 1200;

inline constexpr int MAP_ROWS = 20;
inline constexpr int MAP_COLS = 20;

inline constexpr float PLAYER_SPEED = 220.0f;

inline constexpr float TILE_WIDTH = 64.0f;
inline constexpr float TILE_HEIGHT = 32.0f;

inline constexpr int PLAYER_FRAME_COUNT = 2;
inline constexpr float PLAYER_ANIMATION_SPEED = 4.0f;

// Final on-screen sprite height.
// Width is calculated automatically from the selected sheet aspect ratio.
inline constexpr float PLAYER_DRAW_HEIGHT = 80.0f;
