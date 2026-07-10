#pragma once

struct Layer {

    int order = -1;
    virtual void render() = 0;
    virtual ~Layer() = default;
};