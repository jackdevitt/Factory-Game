// File: src/entities/buildings/machines/machine.h
#pragma once
#include "entities/buildings/building.h"
#include "systems/inventory_system.h"
#include "systems/power_grid.h"
#include <algorithm>
#include <vector>
#include <string>

class Machine : public building {
public:
    
    enum class PowerType {
        None,
        Crank, 
        Electricity
    };

    struct Recipe {
        std::vector<ItemCost> inputs;
        std::vector<ItemCost> outputs;
        float workload = 0.0f;
    };

    std::string group;
    std::vector<ItemCost> cost;
    std::string displayName;

    PowerType powerType = PowerType::None;

    int inputSlots = 0;
    int outputSlots = 0;

    float powerConsumptionRate = 0.0f;
    float workloadPerSecond = 0.0f;

    float batteryCapacity = 0.0f;

    std::vector<Recipe> recipes;

    Inventory inputInventory;
    Inventory outputInventory;

    float workloadApplied = 0.0f;
    const Recipe* activeRecipe = nullptr;

    bool isPowered = false;
    bool isStalled = false;

    float batteryCharge = 0.0f;

    Machine(
        const std::string& id, const std::string& display, const std::string& group, std::vector<ItemCost> cost, 
        coordinate tile, PowerType power, int input, int output, float pcr, float wps, float bc, 
        std::vector<Recipe> recipeList)
        : building(id, display, group, std::move(cost), tile),
          displayName(display),
          powerType(power),
          inputSlots(input),
          outputSlots(output),
          powerConsumptionRate(pcr),
          workloadPerSecond(wps),
          batteryCapacity(bc),
          recipes(std::move(recipeList)),
          inputInventory(input),
          outputInventory(output) {}


    void update(float dt) {
        if (!activeRecipe) {
            activeRecipe = findMatchingRecipe();
        }

        if (!activeRecipe) {
            isPowered = false;
            isStalled = false;
            return;
        }

        isPowered = tryDrawPower(dt);
        isStalled = !isPowered;
        if (!isPowered) return;

        workloadApplied += workloadPerSecond * dt;
        if (workloadApplied >= activeRecipe->workload) {
            completeActiveRecipe();
        }
    }

    // Called by MachinePanel (or any input-handling code) when the player
    // winds a hand crank. No-op for machines that aren't Crank-powered.
    void addCrankCharge(float amount) {
        if (powerType != PowerType::Crank) return;
        batteryCharge = std::min(batteryCharge + amount, batteryCapacity);
    }

private:
    const Recipe* findMatchingRecipe() const {
        for (const auto& r : recipes) {
            if (inputInventory.hasItems(r.inputs)) return &r;
        }
        return nullptr;
    }

    bool tryDrawPower(float dt) {
        switch (powerType) {
            case PowerType::None:
                return true;

            case PowerType::Crank: {
                float needed = powerConsumptionRate * dt;
                if (batteryCharge >= needed) {
                    batteryCharge -= needed;
                    return true;
                }
                return false;
            }

            case PowerType::Electricity: {
                float needed = powerConsumptionRate * dt;
                return power_grid::tryConsume(needed);
            }
        }
        return false;
    }

    void completeActiveRecipe() {
        for (const auto& cost : activeRecipe->inputs) {
            inputInventory.removeItem(cost.itemId, cost.amount);
        }
        for (const auto& out : activeRecipe->outputs) {
            outputInventory.addItem(out.itemId, out.amount);
        }
        workloadApplied = 0.0f;
        activeRecipe = nullptr; // re-evaluate next update, in case the
                                 // same recipe's inputs are still present
    }
};