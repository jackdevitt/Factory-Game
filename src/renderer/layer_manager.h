#pragma once

#include "renderer/layer.h"
#include "renderer/main_layer.h"
#include "renderer/inventory_layer.h"
#include "renderer/pause_layer.h"
#include "renderer/build_layer.h"
#include "renderer/placement_layer.h"

#include <any>
#include <vector>
#include <unordered_map>
#include <string>
#include <algorithm>

namespace layer_manager {

    inline MainLayer mainLayer;
    inline InventoryLayer inventoryLayer;
    inline PauseLayer pauseLayer;
    inline BuildLayer buildLayer;
    inline PlacementLayer placementLayer;

    inline Layer* activeLayer = &mainLayer;

    inline float mouseXPos, mouseYPos;

    inline std::unordered_map<std::string, Layer*>& getLookup() {
        static std::unordered_map<std::string, Layer*> lookup = {
            { "main",      &mainLayer      },
            { "inventory", &inventoryLayer },
            { "pause",     &pauseLayer     },
            { "build",     &buildLayer     },
            { "placement", &placementLayer }
        };
        return lookup;
    }

    inline std::vector<Layer*>& getRenderOrder() {
        static std::vector<Layer*> renderOrder = [] {
            std::vector<Layer*> layers;
            for (auto& [name, layer] : getLookup()) {
                layers.push_back(layer);
            }
            std::sort(layers.begin(), layers.end(), [](const Layer* a, const Layer* b) {
                return a->order < b->order;
            });
            return layers;
        }();
        return renderOrder;
    }

    inline Layer* get(const std::string& name) {
        auto it = getLookup().find(name);
        if (it == getLookup().end()) return nullptr;
        return it->second;
    }

    inline void findActiveLayer() {
        Layer* previous = activeLayer;
 
        std::vector<Layer*> layers = getRenderOrder();
        for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
            if ((*it)->isShown) {
                activeLayer = *it;
                break;
            }
        }
 
        if (activeLayer != previous) {
            if (previous) previous->onFocusLost();
            if (activeLayer) activeLayer->onFocusGained(mouseXPos, mouseYPos);
        }
    }

    template <typename... Args>
    inline void showLayer(const std::string& name, Args&&... args) {
        Layer* layer = get(name);
        if (layer) {
            layer->isShown = true;
            std::vector<std::any> packed{ std::any(std::forward<Args>(args))... };
            layer->onInit(packed);
            findActiveLayer();
        }
    }

    template <typename... Args>
    inline void hideLayer(const std::string& name, Args&&... args) {
        Layer* layer = get(name);
        if (layer) {
             layer->isShown = false;
            std::vector<std::any> packed{ std::any(std::forward<Args>(args))... };
            layer->onExit(packed);
            findActiveLayer();
        }
    }

    inline void scrub() {
        for (auto& [name, layer] : getLookup()) {
            if (layer->order != 0) {
                layer->isShown = false;
            }
        }
    }

    inline void render(float deltaTime) {
        for (Layer* layer : getRenderOrder()) {
            if (layer->isShown) {
                layer->update(deltaTime);
                layer->render();
            }
        }
    }

    inline void handleMouseMotion(float mouseX, float mouseY) {
        mouseXPos = mouseX;
        mouseYPos = mouseY;
        activeLayer->handleMouseMotion(mouseX, mouseY);
    }

    inline bool wireLayers = [] {
        buildLayer.onSelect = [](const std::string& id) {
            event_registry::invoke("toggle_build");
            event_registry::invoke("toggle_placement", (void*)&id);
        };

        mainLayer.onMachineSelected = [](Machine* machine) {
            event_registry::invoke("toggle_machine", (void*)machine);
        };

        return true;
    }();
}