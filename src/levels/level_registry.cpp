// File: src/levels/level_registry.cpp
// Purpose: Level registry implementation.

#include "levels/level_registry.h"

#include "levels/map_creator_export.h"
#include "levels/tutorial_archipelago.h"
#include "levels/tutorial_island.h"

namespace {
const LevelDefinition kLevels[] = {
    {"tutorial_island", buildTutorialIsland},
    {"tutorial_archipelago", buildTutorialArchipelago},
    {"map_creator_export", buildMapCreatorExport}
};
}

// Purpose: Fetch the default level definition.
const LevelDefinition& getDefaultLevel() {
    // TODO undo this when not debugging map creator
    return kLevels[2];
}

// Purpose: Find a level definition by id.
const LevelDefinition* findLevelById(std::string_view id) {
    for (const auto& level : kLevels) {
        if (id == level.id) {
            return &level;
        }
    }
    return nullptr;
}
