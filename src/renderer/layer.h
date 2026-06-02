#pragma once
struct App;

struct Layer {

    int order = -1;
    virtual void render(App& app) = 0;
    virtual ~Layer() = default;
};