#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "systems/input_system.h"

#include <SDL3/SDL.h>
#include <unordered_map>

class toggle_pause : public global_event {
public:

    toggle_pause()
        : global_event("toggle_pause")
    {}

protected:

    void execute(void* data) override {
        if (layer_manager::pauseLayer.isShown) {
            if (layer_manager::pauseLayer.handleEscape()) {
                return;
            }
            input_system::defaultBindings();
            layer_manager::hideLayer("pause");
        } else {

            std::unordered_map<SDL_Keycode, std::string> bindings = {
                {SDLK_ESCAPE, "toggle_pause"}
            };

            input_system::setBindings(bindings);
            layer_manager::showLayer("pause");
        }
    }
};
