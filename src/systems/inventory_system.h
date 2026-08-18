// File: src/systems/inventory_system.h
#pragma once
#include "items/item.h"
#include "items/item_registry.h"
#include "entities/buildings/item_cost.h"
#include "core/config.h"
#include <vector>
#include <optional>
#include <memory>
#include <unordered_map>
#include <algorithm>
#include <string>

struct ItemEntry {
    int total = 0;
    std::vector<int> slotIndices;
};

struct Inventory {
    int capacity;
    std::vector<std::optional<std::shared_ptr<Item>>> slots;
    std::unordered_map<std::string, ItemEntry> itemMap;

    Inventory(int capacity) : capacity(capacity), slots(capacity, std::nullopt) {}

    Inventory() : capacity(INVENTORY_CAPACITY), slots(INVENTORY_CAPACITY, std::nullopt) {}

    int addItem(const std::string& id, int amount) {
        int remaining = amount;

        auto it = itemMap.find(id);
        if (it != itemMap.end() && !it->second.slotIndices.empty()) {
            int activeIdx = it->second.slotIndices.back();
            auto& item = *slots[activeIdx];
            int space = item->stackSize - item->quantity;
            int toAdd = std::min(space, remaining);
            item->quantity += toAdd;
            it->second.total += toAdd;
            remaining -= toAdd;
        }

        while (remaining > 0) {
            int emptyIdx = -1;
            for (int i = 0; i < capacity; ++i) {
                if (!slots[i].has_value()) {
                    emptyIdx = i;
                    break;
                }
            }
            if (emptyIdx == -1) break;

            auto newItem = item_registry::create(id);
            if (!newItem) {
                return remaining;
            }

            newItem->quantity = std::min(remaining, newItem->stackSize);
            remaining -= newItem->quantity;
            slots[emptyIdx] = newItem;

            auto& entry = itemMap[id];
            entry.total += newItem->quantity;
            entry.slotIndices.push_back(emptyIdx);
        }

        return remaining;
    }

    int removeItem(const std::string& id, int amount) {
        auto it = itemMap.find(id);
        if (it == itemMap.end() || it->second.slotIndices.empty()) return amount;

        int remaining = amount;
        auto& entry = it->second;

        while (remaining > 0 && !entry.slotIndices.empty()) {
            int activeIdx = entry.slotIndices.back();
            auto& item = *slots[activeIdx];

            int toRemove = std::min(item->quantity, remaining);
            item->quantity -= toRemove;
            entry.total -= toRemove;
            remaining -= toRemove;

            if (item->quantity <= 0) {
                slots[activeIdx] = std::nullopt;
                entry.slotIndices.pop_back();
            }
        }

        return remaining;
    }

    bool hasItem(const std::string& id, int amount) const {
        auto it = itemMap.find(id);
        if (it == itemMap.end()) return false;
        return it->second.total >= amount;
    }

    bool hasItems(const std::vector<ItemCost>& costs) const {
        for (const auto& cost : costs) {
            if (!hasItem(cost.itemId, cost.amount)) return false;
        }
        return true;
    }
};