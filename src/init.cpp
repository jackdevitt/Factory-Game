#include <SDL3/SDL.h>
#include <iostream>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PLAYER_SPEED = 300.0f; // pixels per second

int main(int argc, char* argv[])
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cout << "SDL could not initialize! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "SDL3 2D Controller Demo",
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        0
    );

    if (!window)
    {
        std::cout << "Window could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer)
    {
        std::cout << "Renderer could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return 1;
    }

    bool running = true;

    float playerX = WINDOW_WIDTH / 2.0f - 25;
    float playerY = WINDOW_HEIGHT / 2.0f - 25;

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

        if (keyState[SDL_SCANCODE_W] || keyState[SDL_SCANCODE_UP])
            playerY -= PLAYER_SPEED * deltaTime;

        if (keyState[SDL_SCANCODE_S] || keyState[SDL_SCANCODE_DOWN])
            playerY += PLAYER_SPEED * deltaTime;

        if (keyState[SDL_SCANCODE_A] || keyState[SDL_SCANCODE_LEFT])
            playerX -= PLAYER_SPEED * deltaTime;

        if (keyState[SDL_SCANCODE_D] || keyState[SDL_SCANCODE_RIGHT])
            playerX += PLAYER_SPEED * deltaTime;

        // Clamp player to screen
        if (playerX < 0) playerX = 0;
        if (playerY < 0) playerY = 0;
        if (playerX > WINDOW_WIDTH - 50) playerX = WINDOW_WIDTH - 50;
        if (playerY > WINDOW_HEIGHT - 50) playerY = WINDOW_HEIGHT - 50;

        // Clear screen
        SDL_SetRenderDrawColor(renderer, 30, 30, 40, 255);
        SDL_RenderClear(renderer);

        // Draw player
        SDL_FRect playerRect = { playerX, playerY, 50, 50 };
        SDL_SetRenderDrawColor(renderer, 200, 60, 60, 255);
        SDL_RenderFillRect(renderer, &playerRect);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}