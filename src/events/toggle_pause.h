#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "renderer/pause_layer.h"
#include "core/game_state.h"

class toggle_pause : public global_event {
public:

    toggle_pause()
        : global_event("toggle_pause")
    {}

protected:

    void execute(void* data) override {
        pause_open = !(pause_open);
        if (pause_open) {
            layer_manager::scrub();
            pauseLayer.onOpen();
            layer_manager::addLayer(&pauseLayer);
        } else {
            layer_manager::removeLayer(&pauseLayer);
        }
        game_state::paused = pause_open;
    }

private:
    inline static PauseLayer pauseLayer;
    bool pause_open = false;
};