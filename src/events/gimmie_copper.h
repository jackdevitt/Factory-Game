#pragma once

#include "global_event.h"
#include "core/game_state.h"
#include "systems/inventory_system.h"

class gimmie_copper : public global_event {
public:

    gimmie_copper()
        : global_event("gimmie_copper")
    {}

protected:

    void execute(void* data) override {
        game_state::inventory.addItem("copper", amountToGive);
    }

private:
    int amountToGive = 60;
};