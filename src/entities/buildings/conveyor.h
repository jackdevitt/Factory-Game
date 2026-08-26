// File: src/entities/buildings/conveyor.h
#pragma once
#include "entities/buildings/building.h"
#include "world/map.h"
#include "core/game_state.h"
#include "items/item_registry.h"
#include <memory>
#include <deque>

constexpr float BELT_ITEM_SPACING = 0.3f;

struct BeltItem {
    std::shared_ptr<Item> item;
    float distance = 0.0f;
};

class Conveyor : public building {
public:
    float speed = 1.0f;
    std::deque<BeltItem> beltItems;

    Conveyor(const std::string& id, const std::string& display, const std::string& group,
              std::vector<ItemRef> cost, coordinate tile, float speed)
        : building(id, display, group, std::move(cost), tile), speed(speed) {}

    bool hasRoomAtBack() const {
        return beltItems.empty() || beltItems.back().distance > BELT_ITEM_SPACING;
    }

    void update(float dt) override {
        building::update(dt);
        advanceItems(dt);
        tryHandoff(game_state::map);
    }

protected:
    virtual Conveyor* getHandoffTarget(Map& map) {
        coordinate fwd = orientationOffset(orientation);
        entity* ahead = map.getEntityAt(static_cast<int>(tileX) + fwd.x, static_cast<int>(tileY) + fwd.y);
        return dynamic_cast<Conveyor*>(ahead);
    }

private:
    void advanceItems(float dt) {
        float maxPos = 1.0f;
        for (auto& belt : beltItems) {
            belt.distance = std::min(belt.distance + speed * dt, maxPos - BELT_ITEM_SPACING);
            maxPos = belt.distance;
        }
    }

    void tryHandoff(Map& map) {
        if (beltItems.empty()) return;
        auto& front = beltItems.front();
        if (front.distance < 1.0f) return;

        Conveyor* target = getHandoffTarget(map);
        if (target && target->hasRoomAtBack()) {
            front.distance = 0.0f;
            target->beltItems.push_back(front);
            beltItems.pop_front();
        }
    }
};