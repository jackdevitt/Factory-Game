// File: src/systems/level_system.h
// Purpose: Runtime level transitions.

#pragma once

struct App;

// Purpose: Check for level transition triggers and swap levels when needed.
// Params: app - app state to update; deltaTime - frame delta in seconds.
void updateLevelTransitions(App& app, float deltaTime);
