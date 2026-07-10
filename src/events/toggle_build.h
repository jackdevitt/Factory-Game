#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "renderer/build_layer.h"

class toggle_build : public global_event {
public:

    toggle_build()
        : global_event("toggle_build")
    {}

    inline static BuildLayer buildLayer;

protected:

    void execute(void* data) override {
        if (!buildLayer.isMenuOpen() && !buildLayer.isPlacing()) {
            layer_manager::scrub();
            layer_manager::addLayer(&buildLayer);
            buildLayer.toggleMenu();
        } else {
            buildLayer.toggleMenu();
            layer_manager::removeLayer(&buildLayer);
        }
    }
};