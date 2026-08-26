#include "world/map.h"
#include "entities/buildings/machines/machine.h"
#include "entities/buildings/conveyor.h"
#include "core/game_state.h"
#include <algorithm>

void Map::registerItem(entity* e) {
    items.push_back(e);

    if (Machine* m = dynamic_cast<Machine*>(e)) {
        game_state::machines.push_back(m);
    } else if (Conveyor* c = dynamic_cast<Conveyor*>(e)) {
        game_state::conveyors.push_back(c);
    }

    registerEntityTiles(e);
}

void Map::unregisterItem(entity* e) {
    if (Machine* m = dynamic_cast<Machine*>(e)) {
        auto& v = game_state::machines;
        v.erase(std::remove(v.begin(), v.end(), m), v.end());
    } else if (Conveyor* c = dynamic_cast<Conveyor*>(e)) {
        auto& v = game_state::conveyors;
        v.erase(std::remove(v.begin(), v.end(), c), v.end());
    }

    items.erase(std::remove(items.begin(), items.end(), e), items.end());
    unregisterEntityTiles(e);
}