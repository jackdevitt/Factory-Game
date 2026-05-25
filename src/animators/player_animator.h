#pragma once

#include "entities/animator.h"

class player_animator : public animator {
public:
    player_animator() : animator(nullptr) {
        registerAction("front",   {0, 1.0f, 3});
        registerAction("front_left",   {1, 1.0f, 3});
        registerAction("left", {2, 1.0f, 3});
        registerAction("back_left",   {3, 1.0f, 3});
        registerAction("back",   {4, 1.0f, 3});
        registerAction("back_right", {5, 1.0f, 3});
        registerAction("right",   {6, 1.0f, 3});
        registerAction("front_right",   {7, 1.0f, 3});

        defaultAction = "front";
    }
};