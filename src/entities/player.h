#pragma once

#include "entities/entity.h"
#include "animators/player_animator.h"
#include "core/config.h"

class Player : public entity {
public:

    float targetX = 0.0f;
    float targetY = 0.0f;
    float logicalX = 0.0f;
    float logicalY = 0.0f;

    Player() : entity("Player", coordinate{0, 0}) {
        setAnimator(new player_animator());
    }

    void update(float deltaTime) override {
        float smoothing = 45 * deltaTime;
        tileX += (targetX - tileX) * smoothing;
        tileY += (targetY - tileY) * smoothing;
        calculateDepth();
        entity::update(deltaTime);
    }
};