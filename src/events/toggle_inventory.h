#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "systems/input_system.h"

#include <SDL3/SDL.h>
#include <unordered_map>

class toggle_inventory : public global_event {
public:

    toggle_inventory()
        : global_event("toggle_inventory")
    {}

protected:

    void execute(void* data) override {
        if (layer_manager::inventoryLayer.isShown) {
            input_system::defaultBindings();
            layer_manager::hideLayer("inventory");
        } else {

            std::unordered_map<SDL_Keycode, std::string> bindings = {
                {SDLK_E, "toggle_inventory"},
                {SDLK_ESCAPE, "toggle_inventory"}
            };

            input_system::setBindings(bindings);
            layer_manager::showLayer("inventory");
        }
    }
};