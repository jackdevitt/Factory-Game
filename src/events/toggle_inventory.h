#pragma once

#include "global_event.h"
#include "renderer/layer_manager.h"
#include "renderer/inventory_layer.h"

class toggle_inventory : public global_event {
public:

    toggle_inventory()
        : global_event("toggle_inventory")
    {}

protected:

    void execute(void* data) override {
        inventory_open = !(inventory_open);
        std::cout << "inventory_open: " << inventory_open << "\n";
        if (inventory_open) {
            layer_manager::addLayer(&inventoryLayer);
        } else {
            layer_manager::removeLayer(&inventoryLayer);
        }
    }

private:
    inline static InventoryLayer inventoryLayer;
    bool inventory_open = false;
};