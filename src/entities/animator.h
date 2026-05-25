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
    std::string currentAction;
    bool play = false;

    animator(renderable* sprite) {
        this->sprite = sprite;
    }

    virtual ~animator() = default;

    void registerAction(const std::string& id, animationData data) {
        actions[id] = data;
    }

    void animate(float deltaTime) {
        if (play) {
            animationTimer += deltaTime;
            if (animationTimer >= 1.0f / currentData.frameRate) {
                animationTimer -= 1.0f / currentData.frameRate;
                sprite->frameIndex++;
                sprite->frameIndex %= currentData.framesPerRow;
            }

            sprite->animationKey = currentData.spriteRow;
        } else {
            sprite->frameIndex = 0;
            animationTimer = 0.0f;
        }
    }

    void setAction(const std::string& id) {
        if (id == currentAction || !actions.count(id)) return;
        currentData = actions.at(id);
        sprite->frameIndex = 0;
        animationTimer = 0.0f;
        currentAction = id;
    }
};