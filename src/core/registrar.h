#pragma once

//Events
#include "events/event_registry.h"
#include "events/toggle_inventory.h"
#include "events/toggle_pause.h"
#include "events/gimmie_iron.h"
#include "events/take_ma_iron.h"
#include "events/gimmie_copper.h"

//Items
#include "items/item_registry.h"
#include "items/iron.h"
#include "items/copper.h"

void registerEvents() {
    event_registry::registerEvent(std::make_shared<toggle_inventory>());
    event_registry::registerEvent(std::make_shared<toggle_pause>());
    event_registry::registerEvent(std::make_shared<gimmie_iron>());
    event_registry::registerEvent(std::make_shared<take_ma_iron>());
    event_registry::registerEvent(std::make_shared<gimmie_copper>());
}

void registerItems() {
    item_registry::registerItem("iron", []{return std::make_shared<Iron>();});
    item_registry::registerItem("copper", []{return std::make_shared<Copper>();});

    game_state::inventory.itemMap["iron"]   = ItemEntry{};
    game_state::inventory.itemMap["copper"] = ItemEntry{};
}

void initRegistry() {
    registerEvents();
    registerItems();
}