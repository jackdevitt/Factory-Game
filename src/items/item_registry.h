#pragma once
#include "items/item.h"
#include <unordered_map>
#include <functional>
#include <memory>
#include <string>

namespace item_registry {

    inline std::unordered_map<std::string, std::function<std::shared_ptr<Item>()>> factories;

    inline void registerItem(const std::string& id, std::function<std::shared_ptr<Item>()> factory) {
        factories[id] = factory;
    }

    inline std::shared_ptr<Item> create(const std::string& id) {
        auto it = factories.find(id);
        if (it == factories.end()) return nullptr;
        return it->second();
    }
}