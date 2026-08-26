#pragma once

#include <any>

struct Layer {

    int order = -1;
    bool isShown = false;
    virtual void render() = 0;
    virtual ~Layer() = default;

    virtual void onInit(const std::vector<std::any>& args) {
        (void)args;
    }

    virtual void onExit(const std::vector<std::any>& args) {
        (void)args;
    }

    virtual void onFocusGained(float mouseX, float mouseY) {}

    virtual void onFocusLost() {}

    virtual void handleMouseMotion(float mouseX, float mouseY) {}

    virtual void handleMouseButton(Uint8 button, float mouseX, float mouseY) {}

    virtual void handleMouseButtonUp(Uint8 button, float mouseX, float mouseY) {}

    virtual void update(float deltaTime) {}
};