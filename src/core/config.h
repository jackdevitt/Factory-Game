// File: src/core/config.h
// Purpose: Shared gameplay and rendering constants.

#pragma once

inline int WINDOW_WIDTH = 0;
inline int WINDOW_HEIGHT = 0;

inline constexpr int MAP_ROWS = 20;
inline constexpr int MAP_COLS = 20;
inline constexpr int VOID_TILE = -1;

inline constexpr float PLAYER_SPEED = 5.0f;

inline constexpr float TILE_WIDTH = 64.0f;
inline constexpr float TILE_HEIGHT = 32.0f;

// Final on-screen sprite height.
// Width is calculated automatically from the selected sheet aspect ratio.
inline constexpr float PLAYER_DRAW_HEIGHT = 80.0f;

//DEBUG MODE (Devs only)
inline constexpr bool DEBUG = false;
inline constexpr bool MAP_CREATOR = false;
inline constexpr const char* MAP_CREATOR_SOURCE_MAP = "src/maps/tutorial_island.txt";
inline constexpr const char* MAP_CREATOR_EXPORT_FILE = "map_creator_export.txt";
