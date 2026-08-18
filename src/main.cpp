#include "core/game_state.h"
#include "core/config.h"
#include "systems/input_system.h"
#include "systems/level_system.h"
#include "systems/map_creator_system.h"
#include "events/event_registry.h"
#include "events/toggle_inventory.h"
#include "renderer/layer_manager.h"
#include "assets/sprite/sprite_registry.h"
#include "assets/font/font_registry.h"
#include "levels/level_registry.h"
#include "items/iron.h"
#include "items/copper.h"
#include "core/registrar.h"
#include "systems/inventory_system.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_image.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_ttf.h>

void updateSprites(float deltaTime) {
    for (auto item : game_state::map.items) {
        item->update(deltaTime);
    }
    game_state::player->update(deltaTime);
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    // SDL init
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return 1;
    }

    // Window
    game_state::window = SDL_CreateWindow("2.5D Factory Builder Prototype", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_FULLSCREEN);
    if (!game_state::window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return 1;
    }
    SDL_GetWindowSize(game_state::window, &WINDOW_WIDTH, &WINDOW_HEIGHT);

    // Renderer
    game_state::renderer = SDL_CreateRenderer(game_state::window, nullptr);
    SDL_SetRenderVSync(game_state::renderer, 1);
    if (!game_state::renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return 1;
    }

    // Assets
    sprite_registry::setRenderer(game_state::renderer);
    if (!sprite_registry::loadAssets()) return 1;

    TTF_Init();
    font_registry::load("ui_large", "C:/Windows/Fonts/arial.ttf", 52);
    font_registry::load("ui", "C:/Windows/Fonts/arial.ttf", 32);
    font_registry::load("ui_small", "C:/Windows/Fonts/arial.ttf", 16);

    // Player and level
    game_state::player = new Player();
    const LevelDefinition& level = getDefaultLevel();
    level.build(game_state::map);
    game_state::player->tileX = game_state::map.playerSpawn.x;
    game_state::player->tileY = game_state::map.playerSpawn.y;
    game_state::player->targetX = game_state::map.playerSpawn.x;
    game_state::player->targetY = game_state::map.playerSpawn.y;
    game_state::player->calculateDepth();

    layer_manager::showLayer("main");
    initRegistry();
    map_creator_system::initialize();

    // Main loop
    Uint64 previousTicks = SDL_GetPerformanceCounter();
    while (game_state::running) {
        Uint64 currentTicks = SDL_GetPerformanceCounter();
        float deltaTime = (float)(currentTicks - previousTicks) / (float)SDL_GetPerformanceFrequency();
        previousTicks = currentTicks;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                game_state::running = false;
            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                WINDOW_WIDTH = event.window.data1;
                WINDOW_HEIGHT = event.window.data2;
            }

            if (layer_manager::pauseLayer.isShown) {
                if (event.type == SDL_EVENT_KEY_DOWN) {
                    input_system::handleKey(event.key.key);
                }
                if (event.type == SDL_EVENT_MOUSE_MOTION)
                    input_system::handleMouseMotion(event.motion.x, event.motion.y);
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                    input_system::handleMouseButton(event.button.button, event.button.x, event.button.y);
                continue;
            }

            if (game_state::mapCreator.enabled) {
                if (event.type == SDL_EVENT_KEY_DOWN &&
                    event.key.key == SDLK_ESCAPE &&
                    !game_state::mapCreator.paletteOpen) {
                    event_registry::invoke("toggle_pause");
                    continue;
                }

                map_creator_system::handleEvent(event);
                continue;
            }

            if (event.type == SDL_EVENT_KEY_DOWN) {
                input_system::handleKey(event.key.key);
            }
            
            if (event.type == SDL_EVENT_MOUSE_MOTION)
                input_system::handleMouseMotion(event.motion.x, event.motion.y);
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                input_system::handleMouseButton(event.button.button, event.button.x, event.button.y);
        }

        if (layer_manager::pauseLayer.isShown) {
            // Pause UI owns the frame; gameplay and creator updates stay frozen.
        } else if (game_state::mapCreator.enabled) {
            map_creator_system::update(deltaTime);
        } else if (!game_state::paused) {
            input_system::handleMovement(game_state::player, deltaTime);
            updateLevelTransitions(deltaTime);
            updateSprites(deltaTime);
        }

        layer_manager::render();
        if (!layer_manager::pauseLayer.isShown) {
            map_creator_system::renderOverlay();
        }
        SDL_RenderPresent(game_state::renderer);
    }

    // Cleanup
    map_creator_system::shutdown();
    sprite_registry::unloadAssets();
    font_registry::cleanup();
    TTF_Quit();
    delete game_state::player;
    SDL_DestroyRenderer(game_state::renderer);
    SDL_DestroyWindow(game_state::window);
    SDL_Quit();

    return 0;
}
