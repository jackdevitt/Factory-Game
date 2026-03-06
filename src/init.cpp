#include <SDL3/SDL.h>
#include <iostream>
#include <memory>
#include "Sprite.h"

const float PLAYER_SPEED = 300.0f; // pixels per second

int main(int argc, char* argv[])
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cout << "SDL could not initialize! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    int WINDOW_WIDTH;
    int WINDOW_HEIGHT;
    SDL_Window* window = SDL_CreateWindow(
        "Factory Game",
        0, 0,
        SDL_WINDOW_FULLSCREEN
    );

    if (!window)
    {
        std::cout << "Window could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_GetWindowSizeInPixels(window, &WINDOW_WIDTH, &WINDOW_HEIGHT);

    SDL_PropertiesID props = SDL_CreateProperties();

    SDL_SetPointerProperty(
        props,
        SDL_PROP_RENDERER_CREATE_WINDOW_POINTER,
        window
    );

    SDL_SetBooleanProperty(
        props,
        SDL_PROP_RENDERER_CREATE_PRESENT_VSYNC_NUMBER,
        true
    );

    SDL_Renderer* renderer = SDL_CreateRendererWithProperties(props);
    if (!renderer)
    {
        std::cout << "Renderer could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    bool running = true;
    int playerYMovement = 0;
    bool playerYMoved = false;
    int playerXMovement = 0;
    bool playerXMoved = false;

    std::unique_ptr<Sprite> player = std::make_unique<Sprite>(renderer, "Man", 2, 2, 204.0f, 246.0f, 8.0f);
    player -> xPos = WINDOW_WIDTH / 2.0f - 25;
    player -> yPos = WINDOW_HEIGHT / 2.0f - 25;

    Uint64 lastTick = SDL_GetTicks();

    while (running)
    {
        Uint64 currentTick = SDL_GetTicks();
        float deltaTime = (currentTick - lastTick) / 1000.0f;
        lastTick = currentTick;

        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
        }

        const bool* keyState = SDL_GetKeyboardState(nullptr);

        playerXMoved = false;
        playerYMoved = false;

        if (keyState[SDL_SCANCODE_W] || keyState[SDL_SCANCODE_UP]) {
            player -> yPos -= PLAYER_SPEED * deltaTime;
            playerYMovement = 1;
            playerYMoved = true;
        }

        if (keyState[SDL_SCANCODE_S] || keyState[SDL_SCANCODE_DOWN]) {
            if (!playerYMoved) {
                player -> yPos += PLAYER_SPEED * deltaTime;
                playerYMovement = -1;
                playerYMoved = true;
            }
        }

        if (keyState[SDL_SCANCODE_A] || keyState[SDL_SCANCODE_LEFT]) {
            player -> xPos -= PLAYER_SPEED * deltaTime;
            playerXMovement = -1;
            playerXMoved = true;
        }

        if (keyState[SDL_SCANCODE_D] || keyState[SDL_SCANCODE_RIGHT]) {
            if (!playerXMoved) {
                player -> xPos += PLAYER_SPEED * deltaTime;
                playerXMovement = 1;
                playerXMoved = true;
            }
        }

        if (!playerXMoved) {
            playerXMovement = 0;
        }
        if (!playerYMoved) {
            playerYMovement = 0;
        }

        if (player -> xPos < 0) {player -> xPos = 0;}
        if (player -> yPos < 0) {player -> yPos = 0;}
        if (player -> xPos > WINDOW_WIDTH - player -> widthPerFrame) {player -> xPos = WINDOW_WIDTH - player -> widthPerFrame;}
        if (player -> yPos > WINDOW_HEIGHT - player -> heightPerFrame) {player -> yPos = WINDOW_HEIGHT - player -> heightPerFrame;}

        SDL_SetRenderDrawColor(renderer, 30, 30, 40, 255);
        SDL_RenderClear(renderer);

        player -> draw(renderer, deltaTime, playerXMovement, playerYMovement);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}