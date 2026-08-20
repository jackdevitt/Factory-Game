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

inline constexpr float PLAYER_DRAW_HEIGHT = 80.0f;

inline constexpr int INVENTORY_CAPACITY = 45;

//DEBUG MODE (Devs only)
inline constexpr bool DEBUG = false;
// Source map loaded when entering runtime map creator mode. Set to "" for scratch mode.
inline constexpr const char* MAP_CREATOR_SOURCE_MAP = "src/maps/tutorial_island.txt";
// Export destination used by the map creator and the debug export level loader.
inline constexpr const char* MAP_CREATOR_EXPORT_FILE = "src/maps/map_creator_export.txt";
