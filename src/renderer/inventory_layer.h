// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"
#include "assets/font/font_registry.h"
#include "assets/sprite/sprite_registry.h"
#include "core/game_state.h"
#include <SDL3_ttf/SDL_ttf.h>
#include <cmath>

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1;
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        // Background dim
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        const int totalSlots = game_state::inventory.capacity;
        const int maxCols = 9;
        const int rows = (int)std::ceil((float)totalSlots / maxCols);
        const float slotSize = 95.0f;
        const float slotBorder = 2.0f;
        const float paddingX = 12.0f;
        const float paddingY = 12.0f;
        const float titleHeight = 48.0f;
        const float dividerHeight = 1.0f;
        const float dividerGap = 10.0f;
        const float panelPaddingX = 16.0f;
        const float panelPaddingY = 16.0f;

        // Panel size derived from slot count
        const float gridW = maxCols * slotSize + (maxCols - 1) * paddingX;
        const float gridH = rows * slotSize + (rows - 1) * paddingY;
        const float panelW = gridW + panelPaddingX * 2.0f;
        const float panelH = titleHeight + dividerGap + dividerHeight + dividerGap + gridH + panelPaddingY;

        // Center panel on screen
        const float panelX = (WINDOW_WIDTH - panelW) / 2.0f;
        const float panelY = (WINDOW_HEIGHT - panelH) / 2.0f;

        // Panel background
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 15, 15, 25, 240);
        SDL_FRect panel = { panelX, panelY, panelW, panelH };
        SDL_RenderFillRect(r, &panel);

        // Panel border
        SDL_SetRenderDrawColor(r, 80, 80, 120, 255);
        SDL_RenderRect(r, &panel);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        // Title centered inside panel
        font_registry::drawText(
            r, "ui", "Inventory",
            panelX + panelW / 2.0f,
            panelY + titleHeight / 2.0f
        );

        // Divider line beneath title
        const float dividerY = panelY + titleHeight + dividerGap;
        SDL_SetRenderDrawColor(r, 80, 80, 120, 255);
        SDL_RenderLine(r,
            panelX + panelPaddingX, dividerY,
            panelX + panelW - panelPaddingX, dividerY
        );

        // Slots
        const float startX = panelX + panelPaddingX;
        const float startY = dividerY + dividerHeight + dividerGap;

        for (int i = 0; i < totalSlots; ++i) {
            int col = i % maxCols;
            int row = i / maxCols;

            float x = startX + col * (slotSize + paddingX);
            float y = startY + row * (slotSize + paddingY);
            SDL_FRect slot = { x, y, slotSize, slotSize };

            bool hovered = mouseX >= x && mouseX <= x + slotSize &&
                           mouseY >= y && mouseY <= y + slotSize;

            // Slot background
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(r, 40, 40, 60, 220);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

            // Slot border
            SDL_SetRenderDrawColor(r, 60, 60, 90, 255);
            SDL_RenderRect(r, &slot);

            // Draw item if slot is occupied
            const auto& slotData = game_state::inventory.slots[i];
            if (slotData.has_value()) {
                const auto& item = *slotData;

                auto& sprite = sprite_registry::get(item->spriteId);
                if (sprite.texture) {
                    // Inset sprite slightly from slot edges
                    SDL_FRect spriteRect = {
                        x + slotBorder * 2,
                        y + slotBorder * 2,
                        slotSize - slotBorder * 4,
                        slotSize - slotBorder * 4
                    };
                    SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
                }

                // Quantity text bottom right
                std::string qtyText = "x" + std::to_string(item->quantity);
                font_registry::drawTextRight(
                    r, "ui_small", qtyText,
                    x + slotSize - 4.0f,
                    y + slotSize - 4.0f
                );
            }

            // Hover outline
            if (hovered) {
                SDL_SetRenderDrawColor(r, 80, 140, 255, 255);
                SDL_RenderRect(r, &slot);
            }
        }
    }
};