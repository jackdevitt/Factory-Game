#pragma once

#include "global_event.h"
#include "entities/buildings/machines/machine.h"
#include "renderer/layer_manager.h"
#include "systems/input_system.h"

#include <SDL3/SDL.h>
#include <unordered_map>

class toggle_machine : public global_event {
public:

    toggle_machine()
        : global_event("toggle_machine")
    {}

protected:

    void execute(void* data) override {
        Machine* machine = static_cast<Machine*>(data); 
        if (layer_manager::inventoryLayer.isShown) {
            input_system::defaultBindings();
            layer_manager::hideLayer("inventory");
        } else {

            std::unordered_map<SDL_Keycode, std::string> bindings = {
                {SDLK_E, "toggle_machine"},
                {SDLK_ESCAPE, "toggle_machine"}
            };

            input_system::setBindings(bindings);
            layer_manager::showLayer("inventory", machine);
        }
    }
};