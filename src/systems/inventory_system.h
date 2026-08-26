// File: src/systems/inventory_system.h
#pragma once
#include "items/item.h"
#include "items/item_registry.h"
#include "entities/buildings/item_ref.h"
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
    bool allowManualInsertion = true;

    Inventory(int capacity, bool allowManualInsertion = true) : capacity(capacity), slots(capacity, std::nullopt), 
    allowManualInsertion(allowManualInsertion) {}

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

    std::optional<std::shared_ptr<Item>> itemAt(int index) const {
        if (index < 0 || index >= capacity) {
            return std::nullopt;
        }
        return slots[index];
    }

    bool hasItem(const std::string& id, int amount) const {
        auto it = itemMap.find(id);
        if (it == itemMap.end()) return false;
        return it->second.total >= amount;
    }

    bool hasItems(const std::vector<ItemRef>& costs) const {
        for (const auto& cost : costs) {
            if (!hasItem(cost.itemId, cost.amount)) return false;
        }
        return true;
    }

    int removeFromSlot(int index, int amount) {
        if (index < 0 || index >= capacity) return amount;
        if (!slots[index].has_value()) return amount;
 
        auto& item = *slots[index];
        int toRemove = std::min(item->quantity, amount);
        item->quantity -= toRemove;
 
        auto it = itemMap.find(item->id);
        if (it != itemMap.end()) {
            it->second.total -= toRemove;
        }
 
        int remaining = amount - toRemove;
 
        if (item->quantity <= 0) {
            if (it != itemMap.end()) {
                auto& indices = it->second.slotIndices;
                indices.erase(std::remove(indices.begin(), indices.end(), index), indices.end());
            }
            slots[index] = std::nullopt;
        }
 
        return remaining;
    }

    bool placeInSlot(int index, std::shared_ptr<Item> item) {
        if (!allowManualInsertion) return false;
        if (index < 0 || index >= capacity) return false;
        if (slots[index].has_value()) return false;
        if (!item || item->quantity <= 0) return false;
 
        slots[index] = item;
 
        auto& entry = itemMap[item->id];
        entry.total += item->quantity;
        entry.slotIndices.push_back(index);
 
        return true;
    }

    int mergeIntoSlot(int index, std::shared_ptr<Item>& incoming) {
        if (!incoming) return 0;
        if (!allowManualInsertion) return incoming->quantity;
        if (index < 0 || index >= capacity) return incoming->quantity;
        if (!slots[index].has_value()) return incoming->quantity;
 
        auto& existing = *slots[index];
        if (existing->id != incoming->id) return incoming->quantity;
 
        int space = existing->stackSize - existing->quantity;
        int toAdd = std::min(space, incoming->quantity);
 
        existing->quantity += toAdd;
        incoming->quantity -= toAdd;
 
        auto it = itemMap.find(existing->id);
        if (it != itemMap.end()) {
            it->second.total += toAdd;
        }
 
        return incoming->quantity;
    }

    bool canAcceptItems(const std::vector<ItemRef>& costs) const {
        int emptySlots = 0;
        for (const auto& s : slots) {
            if (!s.has_value()) emptySlots++;
        }
 
        for (const auto& cost : costs) {
            int remaining = cost.amount;
 
            auto it = itemMap.find(cost.itemId);
            if (it != itemMap.end()) {
                for (int idx : it->second.slotIndices) {
                    const auto& item = *slots[idx];
                    remaining -= (item->stackSize - item->quantity);
                    if (remaining <= 0) { remaining = 0; break; }
                }
            }
 
            if (remaining > 0) {
                auto sample = item_registry::create(cost.itemId);
                if (!sample) return false;
                int perSlot = std::max(1, sample->stackSize);
                int slotsNeeded = (remaining + perSlot - 1) / perSlot;
                if (slotsNeeded > emptySlots) return false;
                emptySlots -= slotsNeeded;
            }
        }
 
        return true;
    }
};