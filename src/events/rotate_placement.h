#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"

class rotate_placement : public global_event {
public:

    rotate_placement()
        : global_event("rotate_placement")
    {}

protected:

    void execute(void* data) override {
        layer_manager::placementLayer.rotate();
    }
};