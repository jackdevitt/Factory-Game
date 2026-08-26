#pragma once

#include "entities/entity.h"
#include "building_registry.h"
#include "item_ref.h"
#include <vector>
#include <string>

enum class BuildingOrientation : int {
    FRONT_LEFT  = 0,
    FRONT_RIGHT = 1,
    BACK_RIGHT  = 2,
    BACK_LEFT   = 3
};

class building : public entity {
public:
    std::vector<ItemRef> cost;
    std::string displayName;
    std::string group;
    BuildingOrientation orientation = BuildingOrientation::FRONT_LEFT;

    building(const std::string& id, const std::string& displayName, const std::string& group, 
        std::vector<ItemRef> cost, coordinate tile)
        : entity(id, tile),
          displayName(displayName),
          group(group),
          cost(std::move(cost)) {
        sprite->animationKey = static_cast<int>(orientation);
    }

    virtual void rotate() {
        int next = (static_cast<int>(orientation) + 1) % 4;
        setOrientation(static_cast<BuildingOrientation>(next));
    }

    virtual void setOrientation(BuildingOrientation o) {
        int previousOrientation = static_cast<int>(orientation);
        int newOrientation = static_cast<int>(o);

        sprite->animationKey = newOrientation;
        orientation = o;

        if (previousOrientation % 2 != newOrientation % 2) {
            std::swap(footprintTiles.x, footprintTiles.y);
            std::swap(hitboxScalar.x, hitboxScalar.y);
            std::swap(hitboxTransform.x, hitboxTransform.y);
        }
        calculateDepth();
    }

    virtual bool canPlaceAt(float /*tileX*/, float /*tileY*/) const {
        return true;
    }

    virtual SDL_FPoint getPlacementOffset() const {
        if (footprintTiles.x == footprintTiles.y) {
            return { 0.0f, 0.0f };
        }

        switch (orientation) {
            case BuildingOrientation::BACK_RIGHT:
            case BuildingOrientation::BACK_LEFT:
                return { footprintTiles.x - 1.0f, footprintTiles.y - 1.0f };
            default:
                return { 0.0f, 0.0f };
        }
    }

    inline coordinate orientationOffset(BuildingOrientation dir) {
        switch (dir) {
            case BuildingOrientation::FRONT_LEFT:  return {0, 1};
            case BuildingOrientation::FRONT_RIGHT: return {1, 0};
            case BuildingOrientation::BACK_RIGHT:  return {0, -1};
            case BuildingOrientation::BACK_LEFT:   return {-1, 0};
        }
        return {0, 0};
    }

    virtual ~building() = default;
};