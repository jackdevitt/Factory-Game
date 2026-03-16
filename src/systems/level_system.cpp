// File: src/systems/level_system.cpp
// Purpose: Runtime level transition handling.

#include "systems/level_system.h"

#include "assets/asset_manager.h"
#include "core/app.h"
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

bool isPlayerInExitZone(const App& app) {
    if (!hasExitZone(app.map)) {
        return false;
    }

    if (usesRowExitZone(app.map)) {
        const int exitEndRow = resolveExitEndRow(app.map);
        return app.player.worldY >= static_cast<float>(app.map.exitZoneStartRow) &&
            app.player.worldY <= static_cast<float>(exitEndRow + 1);
    }

    if (app.map.exitZoneStartCol >= 0) {
        const int exitEndCol = resolveExitEndCol(app.map);
        return app.player.worldX >= static_cast<float>(app.map.exitZoneStartCol) &&
            app.player.worldX <= static_cast<float>(exitEndCol + 1);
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

void applyPlayerSpawn(App& app, const SDL_FPoint& spawn) {
    app.player.worldX = spawn.x;
    app.player.worldY = spawn.y;
    app.player.moving = false;
    resetPlayerAnimation(app.player);
    app.wasInExitZone = isPlayerInExitZone(app);
}

bool switchLevel(App& app, const std::string& levelId, LevelEntrySide entrySide) {
    const LevelDefinition* level = findLevelById(levelId);
    if (!level) {
        SDL_Log("Unknown level id: %s", levelId.c_str());
        return false;
    }

    level->build(app.map);
    const SDL_FPoint spawn = resolveEntrySpawn(app.map, entrySide);
    applyPlayerSpawn(app, spawn);

    if (!loadMapAssets(app, app.map)) {
        SDL_Log("Failed to load assets for level %s", levelId.c_str());
        return false;
    }

    return true;
}

void startFadeOut(App& app, const std::string& targetLevelId, LevelEntrySide entrySide) {
    app.transition.phase = LevelTransitionPhase::FadeOut;
    app.transition.timer = 0.0f;
    app.transition.targetLevelId = targetLevelId;
    app.transition.entrySide = entrySide;
    app.player.moving = false;
    resetPlayerAnimation(app.player);
}
}

// Purpose: Check for level transition triggers and swap levels when needed.
void updateLevelTransitions(App& app, float deltaTime) {
    if (app.transition.phase == LevelTransitionPhase::FadeOut) {
        app.transition.timer += deltaTime;
        if (app.transition.timer >= app.transition.duration) {
            const std::string targetLevelId = app.transition.targetLevelId;
            const LevelEntrySide entrySide = app.transition.entrySide;
            app.transition.targetLevelId.clear();
            app.transition.entrySide = LevelEntrySide::Unknown;

            if (switchLevel(app, targetLevelId, entrySide)) {
                app.transition.phase = LevelTransitionPhase::FadeIn;
                app.transition.timer = 0.0f;
            } else {
                app.transition.phase = LevelTransitionPhase::None;
                app.transition.timer = 0.0f;
            }
        }
        return;
    }

    if (app.transition.phase == LevelTransitionPhase::FadeIn) {
        app.transition.timer += deltaTime;
        if (app.transition.timer >= app.transition.duration) {
            app.transition.phase = LevelTransitionPhase::None;
            app.transition.timer = 0.0f;
        }
        return;
    }

    if (!hasExitZone(app.map)) {
        app.wasInExitZone = false;
        return;
    }

    const bool inExitZone = isPlayerInExitZone(app);
    if (inExitZone && !app.wasInExitZone) {
        const LevelEntrySide exitSide = resolveExitZoneSide(app.map);
        const LevelEntrySide entrySide = resolveOppositeSide(exitSide);
        startFadeOut(app, app.map.exitTargetLevelId, entrySide);
    }

    app.wasInExitZone = inExitZone;
}
