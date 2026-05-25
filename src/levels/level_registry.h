// File: src/levels/level_registry.h
// Purpose: Level discovery and selection helpers.

#pragma once

#include <string_view>

struct Map;

struct LevelDefinition {
    const char* id;
    void (*build)(Map& map);
};

// Purpose: Fetch the default level definition.
const LevelDefinition& getDefaultLevel();

// Purpose: Find a level definition by id.
const LevelDefinition* findLevelById(std::string_view id);
