#pragma once

#include "global_event.h"
#include "systems/map_creator_system.h"

class toggle_map_creator : public global_event {
public:

    toggle_map_creator()
        : global_event("toggle_map_creator")
    {}

protected:

    void execute(void* data) override {
        (void)data;

        if (map_creator_system::isEnabled()) {
            map_creator_system::exit();
        } else {
            map_creator_system::enter();
        }
    }
};
