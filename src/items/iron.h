// File: src/items/iron_ingot.h
#pragma once
#include "items/slot.h"

struct Iron : Slot {
    Iron() : Slot("iron", "Iron", "ui_iron", 200) {}
};