#pragma once
#include <string>

struct Item {

    enum ItemType {
        Material,
        Fluid,
        Gas
    };

    std::string id;
    std::string display_name;
    int quantity = 1;
    ItemType type;
    int stackSize = 1;

    Item(const std::string& id, const std::string& display_name, ItemType type, int stackSize = 200)
        : id(id), display_name(display_name), type(type), stackSize(stackSize)
    {}

    virtual ~Item() = default;
};