// File: src/renderer/inventory/machine_panel.h
#pragma once
#include "panel.h"
#include "entities/buildings/machines/machine.h"
#include "assets/sprite/sprite_registry.h"
#include "assets/font/font_registry.h"
#include <string>

struct MachinePanel : Panel {
    Machine* machine;

    explicit MachinePanel(Machine* m) : machine(m) {}

    void draw(SDL_Renderer* r, const SDL_FRect& contentArea, Uint8 button, float mouseX, float mouseY, PanelSide side) override {
        if (!machine) return;
        Layout layout = computeLayout(contentArea, side);

        SDL_SetRenderDrawColor(r, 18, 18, 22, 235);
        SDL_RenderFillRect(r, &layout.bounds);
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &layout.bounds);

        for (int i = 0; i < machine->inputInventory.capacity; ++i) {
            drawSlot(r, layout.inputX, layout.startY + i * (kSlotSize + kSlotGap), mouseX, mouseY, machine->inputInventory, i);
        }
        for (int i = 0; i < machine->outputInventory.capacity; ++i) {
            drawSlot(r, layout.outputX, layout.startY + i * (kSlotSize + kSlotGap), mouseX, mouseY, machine->outputInventory, i);
        }
    }

    SlotRef findSlot(const SDL_FRect& contentArea, PanelSide side, float mouseX, float mouseY) override {
        if (!machine) return SlotRef{nullptr, -1};
        Layout layout = computeLayout(contentArea, side);

        for (int i = 0; i < machine->inputInventory.capacity; ++i) {
            float y = layout.startY + i * (kSlotSize + kSlotGap);
            if (mouseX >= layout.inputX && mouseX <= layout.inputX + kSlotSize &&
                mouseY >= y && mouseY <= y + kSlotSize) {
                return SlotRef{ &machine->inputInventory, i };
            }
        }

        for (int i = 0; i < machine->outputInventory.capacity; ++i) {
            float y = layout.startY + i * (kSlotSize + kSlotGap);
            if (mouseX >= layout.outputX && mouseX <= layout.outputX + kSlotSize &&
                mouseY >= y && mouseY <= y + kSlotSize) {
                return SlotRef{ &machine->outputInventory, i };
            }
        }

        return SlotRef{nullptr, -1};
    }

private:
    static constexpr float kSlotSize = 95.0f;
    static constexpr float kSlotGap = 8.0f;
    static constexpr float kPad = 16.0f;
    static constexpr float kTopPad = 85.0f;
    static constexpr float kCenterGap = 120.0f;

    struct Layout {
        SDL_FRect bounds;
        float inputX;
        float outputX;
        float startY;
    };

    // Shared by draw() and findSlot() so their geometry can never drift apart.
    Layout computeLayout(const SDL_FRect& contentArea, PanelSide side) const {
        SDL_FRect bounds = resolveBounds(contentArea, side);
        float centerX = bounds.x + bounds.w / 2.0f;
        float inputX = centerX - kCenterGap / 2.0f - kSlotSize;
        float outputX = centerX + kCenterGap / 2.0f;
        float startY = bounds.y + kTopPad;
        return { bounds, inputX, outputX, startY };
    }

    void drawSlot(SDL_Renderer* r, float x, float y, float mouseX, float mouseY, const Inventory& inv, int index) const {
        SDL_FRect slot = { x, y, kSlotSize, kSlotSize };

        bool hovered = mouseX >= x && mouseX <= x + kSlotSize &&
                       mouseY >= y && mouseY <= y + kSlotSize;

        SDL_SetRenderDrawColor(r, hovered ? 55 : 34, hovered ? 60 : 36, hovered ? 70 : 42, 220);
        SDL_RenderFillRect(r, &slot);
        SDL_SetRenderDrawColor(r, 70, 72, 80, 255);
        SDL_RenderRect(r, &slot);

        const auto& slotData = inv.slots[index];
        if (slotData.has_value()) {
            const auto& item = *slotData;
            auto& sprite = sprite_registry::get(item->id);
            if (sprite.texture) {
                float p = 10.0f;
                SDL_FRect spriteRect = { x + p, y + p, kSlotSize - p * 2, kSlotSize - p * 2 };
                SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
            }
            std::string qty = "x" + std::to_string(item->quantity);
            font_registry::drawTextRight(r, "ui_small", qty, x + kSlotSize - 6.0f, y + kSlotSize - 6.0f);
        }
    }
};