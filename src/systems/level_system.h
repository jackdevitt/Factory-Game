// File: src/systems/level_system.h
// Purpose: Runtime level transitions.

#pragma once

struct App;

// Purpose: Check for level transition triggers and swap levels when needed.
// Params: deltaTime - frame delta in seconds.
void updateLevelTransitions(float deltaTime);
