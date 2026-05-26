#pragma once

#include "global_event.h"

class toggle_inventory : public global_event {
public:

    toggle_inventory(bool* paused)
        : global_event("toggle_inventory"),
          paused(paused)
    {}

protected:

    void execute(void* data) override {
        *paused = !(*paused);
    }

private:
    bool* paused;
};