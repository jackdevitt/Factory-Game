#pragma once

#include "global_event.h"
#include "core/game_state.h"
#include "systems/inventory_system.h"

class take_ma_iron : public global_event {
public:

    take_ma_iron()
        : global_event("take_ma_iron")
    {}

protected:

    void execute(void* data) override {
        game_state::inventory.removeItem("iron", amountToTake);
    }

private:
    int amountToTake = 60;
};