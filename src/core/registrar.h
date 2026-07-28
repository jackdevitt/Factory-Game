#pragma once

//Events
#include "events/event_registry.h"
#include "events/toggle_inventory.h"
#include "events/toggle_pause.h"
#include "events/toggle_build.h"
#include "events/toggle_placement.h"
#include "events/gimmie_iron.h"
#include "events/take_ma_iron.h"
#include "events/gimmie_copper.h"
#include "events/rotate_placement.h"

//Items
#include "items/item_registry.h"
#include "items/iron.h"
#include "items/copper.h"

//Buildings
#include "entities/buildings/building_registry.h"
#include "entities/buildings/placeholder_building.h"

void registerEvents() {
    event_registry::registerEvent(std::make_shared<toggle_inventory>());
    event_registry::registerEvent(std::make_shared<toggle_pause>());
    event_registry::registerEvent(std::make_shared<toggle_build>());
    event_registry::registerEvent(std::make_shared<toggle_placement>());
    event_registry::registerEvent(std::make_shared<gimmie_iron>());
    event_registry::registerEvent(std::make_shared<take_ma_iron>());
    event_registry::registerEvent(std::make_shared<gimmie_copper>());
    event_registry::registerEvent(std::make_shared<rotate_placement>());
}

void registerItems() {
    item_registry::registerItem("iron", []{return std::make_shared<Iron>();});
    item_registry::registerItem("copper", []{return std::make_shared<Copper>();});

    game_state::inventory.itemMap["iron"]   = ItemEntry{};
    game_state::inventory.itemMap["copper"] = ItemEntry{};
}

void registerBuildings() {
    building_registry::registerBuilding("Placeholder_Building", BuildingInfo{
        "Placeholder_Building", //ID
        "placeholders", //GROUP NAME
        {{"iron", 100}, {"copper", 50}}, //MATERIAL COST
        [](coordinate tile) { return new placeholder_building(tile); } //ALWAYS INCLUDE THIS LINE
    });
}

void initRegistry() {
    registerEvents();
    registerItems();
    registerBuildings();
}