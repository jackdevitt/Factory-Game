#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "systems/input_system.h"

#include <SDL3/SDL.h>
#include <unordered_map>

class toggle_build : public global_event {
public:

    toggle_build()
        : global_event("toggle_build")
    {}

protected:

    void execute(void* data) override {
        if (layer_manager::buildLayer.isShown) {
            input_system::defaultBindings();
            layer_manager::hideLayer("build");
        } else {

            std::unordered_map<SDL_Keycode, std::string> bindings = {
                {SDLK_B, "toggle_build"},
                {SDLK_ESCAPE, "toggle_build"}
            };

            input_system::setBindings(bindings);
            layer_manager::showLayer("build");
        }
    }
};