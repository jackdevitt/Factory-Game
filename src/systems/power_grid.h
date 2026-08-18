// File: src/systems/power_grid.h
#pragma once

// PLACEHOLDER - stands in for a real power grid system. Electricity-type
// machines call power_grid::tryConsume() each tick they want to process.
// Replace this with whatever your actual grid/network implementation
// looks like; Machine only depends on this function signature.
namespace power_grid {
    inline bool tryConsume(float /*amount*/) {
        // TODO: hook up to a real grid. Returning true means "unlimited
        // power available" so electricity-powered machines behave like
        // PowerType::None until this is implemented.
        return true;
    }
}