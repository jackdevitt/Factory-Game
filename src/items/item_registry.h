#pragma once
#include "items/slot.h"
#include <unordered_map>
#include <functional>
#include <memory>
#include <string>

namespace item_registry {

    inline std::unordered_map<std::string, std::function<std::shared_ptr<Slot>()>> factories;

    inline void registerItem(const std::string& id, std::function<std::shared_ptr<Slot>()> factory) {
        factories[id] = factory;
    }

    inline std::shared_ptr<Slot> create(const std::string& id) {
        auto it = factories.find(id);
        if (it == factories.end()) return nullptr;
        return it->second();
    }
}