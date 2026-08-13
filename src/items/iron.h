// File: src/items/iron_ingot.h
#pragma once
#include "items/item.h"

struct Iron : Item {
    Iron() : Item("iron", "Iron", ItemType::Material, 200) {}
};