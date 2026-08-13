#pragma once
#include "machine.h"
#include "entities/buildings/building_registry.h"

class placeholder_machine : public Machine {
public:

    //ID represents the sprite to use
    static inline const std::string id = "Placeholder_Building";
    static inline const std::string displayName = "Placeholder Machine";
    static inline const std::string group = "Machines";
    static inline const std::vector<ItemCost> cost = {{"iron", 100}, {"copper", 100}};
    static inline const Machine::PowerType powerType = Machine::PowerType::Crank;
    static inline const int inputSlots = 1;
    static inline const int outputSlots = 1;
    static inline const float powerConsumptionRate = 4.0f;
    static inline const float workloadPerSecond = 1.0f;
    static inline const float batteryCapacity = 240.0f;
    static inline const std::vector<Machine::Recipe> recipes = {
        Machine::Recipe {
            {{"iron", 1}}, //inputs
            {{"copper", 1}}, //outputs
            3.0f //workload
        }
    };

    explicit placeholder_machine(coordinate tile) : Machine(
        id,
        displayName,
        group,
        cost,
        tile,
        powerType,
        inputSlots,
        outputSlots,
        powerConsumptionRate,
        workloadPerSecond,
        batteryCapacity,
        recipes
    ) {}
};