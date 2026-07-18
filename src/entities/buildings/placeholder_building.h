// wall_building.h
#pragma once
#include "building.h"

class placeholder_building : public building {
public:
    explicit placeholder_building(coordinate tile) : building("Placeholder_Building", tile) {}
};