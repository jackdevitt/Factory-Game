// File: src/entities/buildings/machines/machine.h
#pragma once
#include "entities/buildings/building.h"
#include "entities/buildings/conveyor.h"
#include "systems/inventory_system.h"
#include "math/coordinate.h"
#include "core/game_state.h"
#include <algorithm>
#include <vector>
#include <string>

class Machine : public building {
public:
    

    struct Recipe {
        std::vector<ItemRef> inputs;
        std::vector<ItemRef> outputs;
        float workload = 0.0f;
    };

    std::string group;
    std::vector<ItemRef> cost;
    std::string displayName;

    float workloadPerSecond = 0.0f;

    std::vector<Recipe> recipes;

    Inventory inputInventory;
    Inventory outputInventory;

    float workloadApplied = 0.0f;
    const Recipe* activeRecipe = nullptr;

    Machine(
        const std::string& id, const std::string& display, const std::string& group, std::vector<ItemRef> cost, 
        coordinate tile, int input, int output, float wps, std::vector<Recipe> recipeList)
        : building(id, display, group, std::move(cost), tile),
          displayName(display),
          workloadPerSecond(wps),
          recipes(std::move(recipeList)),
          inputInventory(input, true),
          outputInventory(output, false) {}


    void update(float deltaTime) {
        if (!activeRecipe) {
            activeRecipe = findMatchingRecipe();
        }

        if (!activeRecipe) {
            return;
        }

        for (ItemRef inputRequirement : activeRecipe->inputs) {
            if (!inputInventory.hasItem(inputRequirement.itemId, inputRequirement.amount)) {
                activeRecipe = nullptr;
                return;
            }
        }

        workloadApplied += workloadPerSecond * deltaTime;
        if (workloadApplied >= activeRecipe->workload) {
            completeActiveRecipe();
        }
    }

    void tryPushOutput(Map& map) {
        coordinate fwd = orientationOffset(orientation);
        entity* ahead = map.getEntityAt(static_cast<int>(tileX) + fwd.x, static_cast<int>(tileY) + fwd.y);
        Conveyor* belt = dynamic_cast<Conveyor*>(ahead);
        if (!belt || !belt->hasRoomAtBack()) return;

        for (int i = 0; i < outputInventory.capacity; ++i) {
            auto slot = outputInventory.itemAt(i);
            if (!slot.has_value()) continue;

            auto singleItem = item_registry::create((*slot)->id);
            if (!singleItem) return;
            singleItem->quantity = 1;

            outputInventory.removeFromSlot(i, 1);
            belt->beltItems.push_back({ singleItem, 0.0f });
            return; // one item per tick is plenty
        }
    }

    void tryPullInput(Map& map) {
        coordinate fwd = orientationOffset(orientation);
        coordinate back = { -fwd.x, -fwd.y };
        entity* behind = map.getEntityAt(static_cast<int>(tileX) + back.x, static_cast<int>(tileY) + back.y);
        Conveyor* belt = dynamic_cast<Conveyor*>(behind);
        if (!belt || belt->beltItems.empty()) return;

        coordinate beltFwd = orientationOffset(belt->orientation);
        if (beltFwd.x != fwd.x || beltFwd.y != fwd.y) return;

        auto& front = belt->beltItems.front();
        if (front.distance < 1.0f) return;

        std::vector<ItemRef> asRef{ ItemRef{ front.item->id, front.item->quantity } };
        if (inputInventory.canAcceptItems(asRef)) {
            inputInventory.addItem(front.item->id, front.item->quantity);
            belt->beltItems.pop_front();
        }
    }

private:
    const Recipe* findMatchingRecipe() const {
        for (const auto& r : recipes) {
            if (inputInventory.hasItems(r.inputs) && outputInventory.canAcceptItems(r.outputs)) {
                return &r;
            }
        }
        return nullptr;
    }

    void completeActiveRecipe() {
        for (const auto& cost : activeRecipe->inputs) {
            inputInventory.removeItem(cost.itemId, cost.amount);
        }
        for (const auto& out : activeRecipe->outputs) {
            outputInventory.addItem(out.itemId, out.amount);
        }
        workloadApplied = 0.0f;
        activeRecipe = nullptr;
    }
};