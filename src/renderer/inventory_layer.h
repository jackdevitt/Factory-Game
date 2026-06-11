// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"
#include "assets/font/font_registry.h"
#include <SDL3_ttf/SDL_ttf.h>
#include <cmath>

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1;
    }

    void render(App& app) override {
        SDL_Renderer* r = app.renderer;

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        const int totalSlots = 56;
        const int maxCols = 8;
        const int rows = (int)std::ceil((float)totalSlots / maxCols);
        const float slotSize = 95.0f;

        const float titleHeight = 48.0f;
        const float titleGap = 12.0f;
        const float panelW = WINDOW_WIDTH * 0.5f;
        const float panelH = WINDOW_HEIGHT * 0.75f;

        const float paddingX = (panelW - maxCols * slotSize) / (maxCols + 1);
        const float paddingY = (panelH - rows * slotSize) / (rows + 1);

        const float totalH = titleHeight + titleGap + panelH;
        const float blockY = (WINDOW_HEIGHT - totalH) / 2.0f;
        const float panelX = (WINDOW_WIDTH - panelW) / 2.0f;
        const float titleY = blockY;
        const float actualPanelY = blockY + titleHeight + titleGap;

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 20, 20, 30, 200);
        SDL_FRect panel = { panelX, actualPanelY, panelW, panelH };
        SDL_RenderFillRect(r, &panel);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        font_registry::drawText(
            r, "ui", "Inventory",
            panelX + panelW / 2.0f,
            titleY + titleHeight / 2.0f - (64.0f / 2.0f)
        );

        for (int i = 0; i < totalSlots; ++i) {
            int col = i % maxCols;
            int row = i / maxCols;

            float x = panelX + paddingX + col * (slotSize + paddingX);
            float y = actualPanelY + paddingY + row * (slotSize + paddingY);
            SDL_FRect slot = { x, y, slotSize, slotSize };

            bool hovered = mouseX >= x && mouseX <= x + slotSize &&
                           mouseY >= y && mouseY <= y + slotSize;

            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(r, 60, 60, 80, 180);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

            if (hovered) {
                SDL_SetRenderDrawColor(r, 80, 140, 255, 255);
                SDL_RenderRect(r, &slot);
            }
        }
    }
};