#pragma once

#include "renderer/layer.h"
#include <vector>
#include <algorithm>

namespace layer_manager {

    inline std::vector<Layer*>& getLayers() {
        static std::vector<Layer*> renderLayers;
        return renderLayers;
    }

    inline void addLayer(Layer* layer) {
        auto& renderLayers = getLayers();
        
        if (std::find(renderLayers.begin(), renderLayers.end(), layer) != renderLayers.end())
            return;

        auto it = std::lower_bound(
            renderLayers.begin(), renderLayers.end(), layer,
            [](const Layer* a, const Layer* b) {
                return a->order < b->order;
            }
        );
        renderLayers.insert(it, layer);
    }

    inline void removeLayer(Layer* layer) {
        auto& renderLayers = getLayers();
        auto it = std::find(renderLayers.begin(), renderLayers.end(), layer);
        if (it != renderLayers.end()) {
            renderLayers.erase(it);
        }
    }

    inline void scrub() {
        auto& renderLayers = getLayers();
        renderLayers.erase(
            std::remove_if(renderLayers.begin(), renderLayers.end(),[](const Layer* layer) { 
                return layer->order != 0; 
            }), renderLayers.end()
        );
    }
}