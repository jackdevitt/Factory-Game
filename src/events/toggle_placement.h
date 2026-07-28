#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "systems/input_system.h"

#include <SDL3/SDL.h>
#include <unordered_map>

class toggle_placement : public global_event {
public:

    toggle_placement()
        : global_event("toggle_placement")
    {}

protected:

    void execute(void* data) override {

        const std::string& buildingId = *static_cast<const std::string*>(data);

        if (layer_manager::placementLayer.isShown) {
            input_system::defaultBindings();
            layer_manager::hideLayer("placement");
        } else {

            std::unordered_map<SDL_Keycode, std::string> bindings = {
                {SDLK_B, "toggle_placement"},
                {SDLK_ESCAPE, "toggle_placement"},
                {SDLK_R, "rotate_placement"}
            };

            input_system::setBindings(bindings);
            layer_manager::showLayer("placement", buildingId);
        }
    }
};