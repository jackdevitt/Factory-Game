// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"
#include "assets/font/font_registry.h"
#include "assets/sprite/sprite_registry.h"
#include "core/game_state.h"
#include <SDL3/SDL_ttf.h>
#include <cmath>
#include <string>

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1;
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        // Background dim
        SDL_SetRenderDrawColor(r, 0, 0, 0, 190);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);

        const int totalSlots = game_state::inventory.capacity;
        const int maxCols = 9;
        const int rows = (int)std::ceil((float)totalSlots / maxCols);
        const float slotSize = 95.0f;
        const float slotBorderWidth = 2.0f;
        const float paddingX = 12.0f;
        const float paddingY = 12.0f;
        const float titleHeight = 48.0f;
        const float dividerGap = 10.0f;
        const float panelPaddingX = 16.0f;
        const float panelPaddingY = 16.0f;

        const float gridW = maxCols * slotSize + (maxCols - 1) * paddingX;
        const float gridH = rows * slotSize + (rows - 1) * paddingY;
        const float panelW = gridW + panelPaddingX * 2.0f;
        const float panelH = titleHeight + dividerGap + 1.0f + dividerGap + gridH + panelPaddingY;

        const float panelX = (WINDOW_WIDTH - panelW) / 2.0f;
        const float panelY = (WINDOW_HEIGHT - panelH) / 2.0f;

        // Panel background - matches BuildLayer's panel color/border exactly
        SDL_SetRenderDrawColor(r, 18, 18, 22, 235);
        SDL_FRect panel = { panelX, panelY, panelW, panelH };
        SDL_RenderFillRect(r, &panel);

        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &panel);

        // Title bar strip, subtly distinct from the panel body
        SDL_FRect titleBar = { panelX, panelY, panelW, titleHeight };
        SDL_SetRenderDrawColor(r, 28, 28, 34, 255);
        SDL_RenderFillRect(r, &titleBar);
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &titleBar);

        font_registry::drawText(
            r, "ui", "Inventory",
            panelX + panelW / 2.0f,
            panelY + titleHeight / 2.0f,
            SDL_Color{ 235, 235, 235, 255 }
        );

        const float dividerY = panelY + titleHeight + dividerGap;
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderLine(r,
            panelX + panelPaddingX, dividerY,
            panelX + panelW - panelPaddingX, dividerY
        );

        const float startX = panelX + panelPaddingX;
        const float startY = dividerY + 1.0f + dividerGap;

        int hoveredIndex = -1;

        for (int i = 0; i < totalSlots; ++i) {
            int col = i % maxCols;
            int row = i / maxCols;

            float x = startX + col * (slotSize + paddingX);
            float y = startY + row * (slotSize + paddingY);
            SDL_FRect slot = { x, y, slotSize, slotSize };

            bool hovered = mouseX >= x && mouseX <= x + slotSize &&
                           mouseY >= y && mouseY <= y + slotSize;
            if (hovered) hoveredIndex = i;

            const auto& slotData = game_state::inventory.slots[i];
            bool occupied = slotData.has_value();

            // Slot background/border - same hover treatment as BuildLayer's slots
            SDL_Color slotBg = hovered ? SDL_Color{55, 60, 70, 255} : SDL_Color{34, 36, 42, 220};
            SDL_Color slotBorder = hovered ? SDL_Color{140, 180, 255, 255} : SDL_Color{70, 72, 80, 255};

            SDL_SetRenderDrawColor(r, slotBg.r, slotBg.g, slotBg.b, slotBg.a);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawColor(r, slotBorder.r, slotBorder.g, slotBorder.b, slotBorder.a);
            SDL_RenderRect(r, &slot);

            if (occupied) {
                const auto& item = *slotData;

                auto& sprite = sprite_registry::get(item->spriteId);
                if (sprite.texture) {
                    SDL_FRect spriteRect = {
                        x + slotBorderWidth * 2,
                        y + slotBorderWidth * 2,
                        slotSize - slotBorderWidth * 4,
                        slotSize - slotBorderWidth * 4
                    };
                    SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
                }

                std::string qtyText = "x" + std::to_string(item->quantity);
                font_registry::drawTextRight(
                    r, "ui_small", qtyText,
                    x + slotSize - 4.0f,
                    y + slotSize - 4.0f
                );
            }
        }

        // Hover tooltip - mirrors BuildLayer's tooltip style, shown above
        // whichever occupied slot the mouse is currently over.
        if (hoveredIndex >= 0 && game_state::inventory.slots[hoveredIndex].has_value()) {
            renderSlotTooltip(r, hoveredIndex, startX, startY, slotSize, paddingX, paddingY, maxCols);
        }

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }

private:
    void renderSlotTooltip(SDL_Renderer* r, int index, float startX, float startY,
                            float slotSize, float paddingX, float paddingY, int maxCols) const {
        const auto& item = *game_state::inventory.slots[index];

        int col = index % maxCols;
        int row = index / maxCols;
        float slotX = startX + col * (slotSize + paddingX);
        float slotY = startY + row * (slotSize + paddingY);

        // ASSUMPTION: item objects expose spriteId but not necessarily a
        // separate display name - falling back to spriteId as the label.
        // Swap this for item->displayName (or similar) if that exists.
        std::string label = item->spriteId;
        std::string qtyLine = "Qty: " + std::to_string(item->quantity);

        float tooltipWidth = 160.0f;
        float tooltipHeight = 48.0f;
        float centerX = slotX + slotSize / 2.0f;

        SDL_FRect tooltipRect = {
            centerX - tooltipWidth / 2.0f,
            slotY - tooltipHeight - 10.0f,
            tooltipWidth,
            tooltipHeight
        };

        // Clamp so the tooltip never draws off the top of the screen for
        // items in the first row.
        if (tooltipRect.y < 4.0f) {
            tooltipRect.y = slotY + slotSize + 10.0f;
        }

        SDL_SetRenderDrawColor(r, 15, 15, 18, 235);
        SDL_RenderFillRect(r, &tooltipRect);
        SDL_SetRenderDrawColor(r, 140, 180, 255, 255);
        SDL_RenderRect(r, &tooltipRect);

        font_registry::drawText(r, "ui_small", label,
            centerX, tooltipRect.y + 14.0f,
            SDL_Color{ 235, 235, 235, 255 });

        font_registry::drawText(r, "ui_small", qtyLine,
            centerX, tooltipRect.y + 32.0f,
            SDL_Color{ 210, 200, 140, 255 });
    }
};