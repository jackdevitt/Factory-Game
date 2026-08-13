#pragma once
#include "items/item.h"

struct Copper : Item {
    Copper() : Item("copper", "Copper", ItemType::Material, 200) {}
};