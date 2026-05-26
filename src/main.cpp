// File: src/main.cpp
// Purpose: Application entry point and main loop.

#include "core/app.h"
#include "core/config.h"
#include "systems/input_system.h"
#include "systems/map_creator_system.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

void handleInput(App& app, float deltaTime);
void update(App& app, float deltaTime);
void render(App& app);

void updateSprites(App& app, float deltaTime) {
    for (auto item : app.map.items) {
        item->update(deltaTime);
    }
    app.player->update(deltaTime);
}

// Purpose: Run the main game loop.
// Params: argc/argv - command-line arguments (unused).
// Returns: process exit code (0 for success, non-zero for failure).
int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    App app;

    // Initialize SDL and game state.
    if (!init(app)) {
        cleanup(app);
        return 1;
    }

    // Track frame timing for delta time.
    Uint64 previousTicks = SDL_GetPerformanceCounter();

    while (app.running) {
        Uint64 currentTicks = SDL_GetPerformanceCounter();
        float deltaTime = (float)(currentTicks - previousTicks) / (float)SDL_GetPerformanceFrequency();
        previousTicks = currentTicks;

        // Process SDL events.
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                app.running = false;
            }
            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                WINDOW_WIDTH = event.window.data1;
                WINDOW_HEIGHT = event.window.data2;
            }

            if (app.mapCreator.enabled) {
                map_creator_system::handleEvent(app, event);
            } else if (event.type == SDL_EVENT_KEY_DOWN) {
                input_system::handleKey(event.key.key);
            }
        }

        if (app.mapCreator.enabled) {
            map_creator_system::update(app, deltaTime);
        } else {
            input_system::handleMovement(app.player, deltaTime, app);
            updateSprites(app, deltaTime);
        }
        render(app);
    }

    // Shutdown and release resources.
    cleanup(app);
    return 0;
}
