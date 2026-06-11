// File: src/main.cpp
// Purpose: Application entry point and main loop.

#include "core/app.h"
#include "core/config.h"
#include "systems/input_system.h"
#include "events/event_registry.h"
#include "events/toggle_inventory.h"
#include "renderer/layer_manager.h"
#include "renderer/main_layer.h"
#include "assets/font/font_registry.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <vector>

bool paused = false;

void handleInput(App& app, float deltaTime);
void update(App& app, float deltaTime);

void updateSprites(App& app, float deltaTime) {
    for (auto item : app.map.items) {
        item->update(deltaTime);
    }
    app.player->update(deltaTime);
}

void registerEvents() {
    event_registry::registerEvent(std::make_shared<toggle_inventory>());
}

// Purpose: Run the main game loop.
// Params: argc/argv - command-line arguments (unused).
// Returns: process exit code (0 for success, non-zero for failure).
int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    App app;

    TTF_Init();
    font_registry::load("ui", "assets/fonts/Montserrat-Regular.ttf", 64);

    // Initialize SDL and game state.
    if (!init(app)) {
        cleanup(app);
        return 1;
    }

    static MainLayer mainLayer;

    layer_manager::addLayer(&mainLayer);
    registerEvents();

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
            if (event.type == SDL_EVENT_KEY_DOWN)
                input_system::handleKey(event.key.key);
        }

        if (!paused) {
            input_system::handleMovement(app.player, deltaTime, app);
            updateSprites(app, deltaTime);
        }

        for (auto* layer : layer_manager::getLayers()) {
            layer->render(app);
        }
        SDL_RenderPresent(app.renderer);
    }

    // Shutdown and release resources.
    font_registry::cleanup();
    TTF_Quit();
    cleanup(app);
    return 0;
}
