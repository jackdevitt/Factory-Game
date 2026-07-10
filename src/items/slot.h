#pragma once
#include <string>

struct Slot {
    std::string id;
    std::string display_name;
    std::string spriteId;
    int quantity = 1;
    int stackSize = 1;

    Slot(const std::string& id, const std::string& display_name, const std::string& spriteId, int stackSize = 200)
        : id(id), display_name(display_name), spriteId(spriteId), stackSize(stackSize)
    {}

    virtual ~Slot() = default;
};