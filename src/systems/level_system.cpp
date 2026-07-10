// File: src/systems/level_system.cpp
// Purpose: Runtime level transition handling.

#include "systems/level_system.h"

#include "core/game_state.h"
#include "core/config.h"
#include "levels/level_registry.h"

#include <string>

namespace {
bool hasExitZone(const Map& map) {
    const bool hasRowExitZone = map.exitZoneStartRow >= 0 &&
        map.exitZoneEndRow >= map.exitZoneStartRow;
    const bool hasColExitZone = map.exitZoneStartCol >= 0;
    return !map.exitTargetLevelId.empty() && (hasRowExitZone || hasColExitZone);
}

bool usesRowExitZone(const Map& map) {
    return map.exitZoneStartRow >= 0 && map.exitZoneEndRow >= map.exitZoneStartRow;
}

int resolveExitEndCol(const Map& map) {
    if (map.exitZoneEndCol >= map.exitZoneStartCol) {
        return map.exitZoneEndCol;
    }
    return MAP_COLS - 1;
}

int resolveExitEndRow(const Map& map) {
    if (map.exitZoneEndRow >= map.exitZoneStartRow) {
        return map.exitZoneEndRow;
    }
    return MAP_ROWS - 1;
}

bool isPlayerInExitZone() {
    if (!hasExitZone(game_state::map)) {
        return false;
    }

    if (usesRowExitZone(game_state::map)) {
        const int exitEndRow = resolveExitEndRow(game_state::map);
        return game_state::player->tileY >= static_cast<float>(game_state::map.exitZoneStartRow) &&
            game_state::player->tileY <= static_cast<float>(exitEndRow + 1);
    }

    if (game_state::map.exitZoneStartCol >= 0) {
        const int exitEndCol = resolveExitEndCol(game_state::map);
        return game_state::player->tileX >= static_cast<float>(game_state::map.exitZoneStartCol) &&
            game_state::player->tileX <= static_cast<float>(exitEndCol + 1);
    }

    return false;
}

LevelEntrySide resolveExitZoneSide(const Map& map) {
    if (!hasExitZone(map)) {
        return LevelEntrySide::Unknown;
    }

    if (usesRowExitZone(map)) {
        if (map.exitZoneStartRow <= 0) {
            return LevelEntrySide::Up;
        }
        if (resolveExitEndRow(map) >= MAP_ROWS - 1) {
            return LevelEntrySide::Down;
        }
        return LevelEntrySide::Unknown;
    }

    if (map.exitZoneStartCol <= 0) {
        return LevelEntrySide::Left;
    }
    if (resolveExitEndCol(map) >= MAP_COLS - 1) {
        return LevelEntrySide::Right;
    }

    return LevelEntrySide::Unknown;
}

LevelEntrySide resolveOppositeSide(LevelEntrySide side) {
    switch (side) {
        case LevelEntrySide::Left:
            return LevelEntrySide::Right;
        case LevelEntrySide::Right:
            return LevelEntrySide::Left;
        case LevelEntrySide::Up:
            return LevelEntrySide::Down;
        case LevelEntrySide::Down:
            return LevelEntrySide::Up;
        case LevelEntrySide::Unknown:
        default:
            return LevelEntrySide::Unknown;
    }
}

SDL_FPoint resolveEntrySpawn(const Map& map, LevelEntrySide entrySide) {
    SDL_FPoint spawn = map.playerSpawn;
    const LevelEntrySide zoneSide = resolveExitZoneSide(map);

    if (entrySide == LevelEntrySide::Left || entrySide == LevelEntrySide::Right) {
        if (!usesRowExitZone(map) && map.exitZoneStartCol >= 0 && zoneSide == entrySide) {
            const int exitEndCol = resolveExitEndCol(map);
            spawn.x = (static_cast<float>(map.exitZoneStartCol) + static_cast<float>(exitEndCol)) / 2.0f;
        }
        return spawn;
    }

    if (entrySide == LevelEntrySide::Up || entrySide == LevelEntrySide::Down) {
        if (usesRowExitZone(map) && zoneSide == entrySide) {
            const int exitEndRow = resolveExitEndRow(map);
            spawn.y = (static_cast<float>(map.exitZoneStartRow) + static_cast<float>(exitEndRow)) / 2.0f;
        }
        return spawn;
    }

    return spawn;
}

void applyPlayerSpawn(const SDL_FPoint& spawn) {
    game_state::player->tileX = spawn.x;
    game_state::player->tileY = spawn.y;
    game_state::wasInExitZone = isPlayerInExitZone();
}

bool switchLevel(const std::string& levelId, LevelEntrySide entrySide) {
    
    const LevelDefinition* level = findLevelById(levelId);
    if (!level) {
        SDL_Log("Unknown level id: %s", levelId.c_str());
        return false;
    }

    level->build(game_state::map);
    const SDL_FPoint spawn = resolveEntrySpawn(game_state::map, entrySide);
    applyPlayerSpawn(spawn);

    return true;
}

void startFadeOut(const std::string& targetLevelId, LevelEntrySide entrySide) {
    game_state::transition.phase = LevelTransitionPhase::FadeOut;
    game_state::transition.timer = 0.0f;
    game_state::transition.targetLevelId = targetLevelId;
    game_state::transition.entrySide = entrySide;
}
}

// Purpose: Check for level transition triggers and swap levels when needed.
void updateLevelTransitions(float deltaTime) {
    if (game_state::transition.phase == LevelTransitionPhase::FadeOut) {
        game_state::transition.timer += deltaTime;
        if (game_state::transition.timer >= game_state::transition.duration) {
            const std::string targetLevelId = game_state::transition.targetLevelId;
            const LevelEntrySide entrySide = game_state::transition.entrySide;
            game_state::transition.targetLevelId.clear();
            game_state::transition.entrySide = LevelEntrySide::Unknown;

            if (switchLevel(targetLevelId, entrySide)) {
                game_state::transition.phase = LevelTransitionPhase::FadeIn;
                game_state::transition.timer = 0.0f;
            } else {
                game_state::transition.phase = LevelTransitionPhase::None;
                game_state::transition.timer = 0.0f;
            }
        }
        return;
    }

    if (game_state::transition.phase == LevelTransitionPhase::FadeIn) {
        game_state::transition.timer += deltaTime;
        if (game_state::transition.timer >= game_state::transition.duration) {
            game_state::transition.phase = LevelTransitionPhase::None;
            game_state::transition.timer = 0.0f;
        }
        return;
    }

    if (!hasExitZone(game_state::map)) {
        game_state::wasInExitZone = false;
        return;
    }

    const bool inExitZone = isPlayerInExitZone();
    if (inExitZone && !game_state::wasInExitZone) {
        const LevelEntrySide exitSide = resolveExitZoneSide(game_state::map);
        const LevelEntrySide entrySide = resolveOppositeSide(exitSide);
        startFadeOut(game_state::map.exitTargetLevelId, entrySide);
    }

    game_state::wasInExitZone = inExitZone;
}
