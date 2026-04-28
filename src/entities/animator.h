#pragma once

#include "renderable.h"

#include <unordered_map>
#include <string>

class animator {
public:

    struct animationData {
        int spriteRow;
        float frameRate;
        int framesPerRow;
    };

    renderable* sprite;
    std::unordered_map<std::string, animationData> actions;
    float animationTimer = 0.0f;
    animationData currentData = {0, 1.0f, 1};
    std::string defaultAction;

    animator(renderable* sprite) {
        this->sprite = sprite;
    }

    virtual ~animator() = default;

    void registerAction(const std::string& id, animationData data) {
        actions[id] = data;
    }

    void animate(float deltaTime) {
        animationTimer += deltaTime;
        if (animationTimer >= 1.0f / currentData.frameRate) {
            animationTimer -= 1.0f / currentData.frameRate;
            sprite->frameIndex++;
            sprite->frameIndex %= currentData.framesPerRow;
        }

        sprite->animationKey = currentData.spriteRow;
    }

    void setAction(const std::string& id) {
        currentData = actions.at(id);
        sprite->frameIndex = 0;
        animationTimer = 0.0f;
    }
};