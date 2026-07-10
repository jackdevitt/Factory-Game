#pragma once

#include "global_event.h"
#include "core/game_state.h"
#include "systems/inventory_system.h"

class gimmie_iron : public global_event {
public:

    gimmie_iron()
        : global_event("gimmie_iron")
    {}

protected:

    void execute(void* data) override {
        game_state::inventory.addItem("iron", amountToGive);
    }

private:
    int amountToGive = 60;
};