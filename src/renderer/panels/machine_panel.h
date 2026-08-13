// File: src/renderer/inventory/machine_panel.h
#pragma once
#include "panel.h"
#include "entities/buildings/machines/machine.h"
#include "assets/font/font_registry.h"
#include "assets/sprite/sprite_registry.h"
#include <algorithm>
#include <cmath>
#include <string>

struct MachinePanel : Panel {
    Machine* machine;

    explicit MachinePanel(Machine* m) : machine(m) {}

    void draw(SDL_Renderer* r, const SDL_FRect& contentArea, Uint8 button, float mouseX, float mouseY, PanelSide side) override {
        SDL_FRect bounds = resolveBounds(contentArea, side);

        SDL_SetRenderDrawColor(r, 18, 18, 22, 235);
        SDL_RenderFillRect(r, &bounds);
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &bounds);

        if (!machine) return;

        const float pad = 16.0f;
        float y = bounds.y + pad;

        font_registry::drawText(r, "ui", machine->displayName,
            bounds.x + bounds.w / 2.0f, y, SDL_Color{235, 235, 235, 255});
        y += 36.0f;

        y = drawSlotRow(r, bounds, y, mouseX, mouseY, "Input", machine->inputInventory);
        y += 16.0f;
        y = drawSlotRow(r, bounds, y, mouseX, mouseY, "Output", machine->outputInventory);
        y += 20.0f;

        y = drawWorkloadBar(r, bounds, y);
        y += 20.0f;

        drawPowerSection(r, bounds, button, mouseX, mouseY, y);
    }

private:
    static constexpr float kSlotSize = 56.0f;
    static constexpr float kSlotGap = 8.0f;
    static constexpr float kCrankRadius = 26.0f;

    float drawSlotRow(SDL_Renderer* r, const SDL_FRect& bounds, float y,
                       float mouseX, float mouseY,
                       const std::string& label, const Inventory& inv) {
        font_registry::drawText(r, "ui_small", label,
            bounds.x + bounds.w / 2.0f, y, SDL_Color{190, 190, 195, 255});
        y += 20.0f;

        int count = inv.capacity;
        float totalWidth = count * kSlotSize + (count - 1) * kSlotGap;
        float startX = bounds.x + bounds.w / 2.0f - totalWidth / 2.0f;

        for (int i = 0; i < count; ++i) {
            float x = startX + i * (kSlotSize + kSlotGap);
            SDL_FRect slot = { x, y, kSlotSize, kSlotSize };

            bool hovered = mouseX >= x && mouseX <= x + kSlotSize &&
                           mouseY >= y && mouseY <= y + kSlotSize;

            SDL_SetRenderDrawColor(r, hovered ? 55 : 34, hovered ? 60 : 36, hovered ? 70 : 42, 220);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawColor(r, 70, 72, 80, 255);
            SDL_RenderRect(r, &slot);

            const auto& slotData = inv.slots[i];
            if (slotData.has_value()) {
                const auto& item = *slotData;
                auto& sprite = sprite_registry::get(item->id);
                if (sprite.texture) {
                    float p = 6.0f;
                    SDL_FRect spriteRect = { x + p, y + p, kSlotSize - p * 2, kSlotSize - p * 2 };
                    SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
                }
                std::string qty = "x" + std::to_string(item->quantity);
                font_registry::drawTextRight(r, "ui_small", qty, x + kSlotSize - 4.0f, y + kSlotSize - 4.0f);
            }
        }

        return y + kSlotSize;
    }

    float drawWorkloadBar(SDL_Renderer* r, const SDL_FRect& bounds, float y) {
        const float pad = 16.0f;
        const float barHeight = 22.0f;
        SDL_FRect barBounds = { bounds.x + pad, y, bounds.w - pad * 2.0f, barHeight };

        SDL_SetRenderDrawColor(r, 34, 36, 42, 255);
        SDL_RenderFillRect(r, &barBounds);

        float pct = 0.0f;
        std::string label = "Idle";
        if (machine->activeRecipe && machine->activeRecipe->workload > 0.0f) {
            pct = std::clamp(machine->workloadApplied / machine->activeRecipe->workload, 0.0f, 1.0f);
            label = machine->isStalled ? "Stalled - no power" : "Working";
        }

        SDL_FRect fill = barBounds;
        fill.w *= pct;
        SDL_Color fillColor = machine->isStalled
            ? SDL_Color{200, 90, 70, 255}
            : SDL_Color{90, 200, 130, 255};
        SDL_SetRenderDrawColor(r, fillColor.r, fillColor.g, fillColor.b, fillColor.a);
        SDL_RenderFillRect(r, &fill);

        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &barBounds);

        font_registry::drawText(r, "ui_small", label,
            barBounds.x + barBounds.w / 2.0f, barBounds.y + barHeight / 2.0f,
            SDL_Color{ 235, 235, 235, 255 });

        return barBounds.y + barHeight;
    }

    void drawPowerSection(SDL_Renderer* r, const SDL_FRect& bounds, Uint8 button, float mouseX, float mouseY, float y) {
        float centerX = bounds.x + bounds.w / 2.0f;

        switch (machine->powerType) {
            case Machine::PowerType::None:
                font_registry::drawText(r, "ui_small", "No power required",
                    centerX, y, SDL_Color{160, 160, 165, 255});
                break;

            case Machine::PowerType::Electricity: {
                std::string label = machine->isPowered ? "Grid: connected" : "Grid: insufficient power";
                SDL_Color color = machine->isPowered
                    ? SDL_Color{120, 200, 255, 255}
                    : SDL_Color{220, 90, 90, 255};
                font_registry::drawText(r, "ui_small", label, centerX, y, color);
                break;
            }

            case Machine::PowerType::Crank:
                drawCrank(r, bounds, button, mouseX, mouseY, centerX, y);
                break;
        }
    }

    void drawCrank(SDL_Renderer* r, const SDL_FRect& bounds, Uint8 button, float mouseX, float mouseY, float centerX, float y) {
        float crankY = y + kCrankRadius + 10.0f;
        SDL_FPoint center = { centerX, crankY };

        bool leftDown = (button == SDL_BUTTON_LEFT);

        float dx = mouseX - center.x;
        float dy = mouseY - center.y;
        bool hoveringCrank = (dx * dx + dy * dy) <= (kCrankRadius * kCrankRadius);

        if (hoveringCrank && leftDown) {
            // Fixed charge-per-rendered-frame while held. Frame-rate
            // dependent - swap for a dt-based amount if Panel::draw ever
            // gains a delta-time parameter.
            machine->addCrankCharge(2.0f);
        }

        SDL_Color crankColor = (hoveringCrank && leftDown)
            ? SDL_Color{140, 180, 255, 255}
            : SDL_Color{90, 90, 100, 255};

        SDL_SetRenderDrawColor(r, crankColor.r, crankColor.g, crankColor.b, crankColor.a);
        drawFilledCircle(r, center, kCrankRadius);
        SDL_SetRenderDrawColor(r, 40, 40, 46, 255);
        drawFilledCircle(r, center, kCrankRadius * 0.35f);

        font_registry::drawText(r, "ui_small", "Hold to wind",
            centerX, crankY + kCrankRadius + 18.0f, SDL_Color{170, 170, 180, 255});

        // Battery gauge below the crank
        float gaugeY = crankY + kCrankRadius + 36.0f;
        float gaugeW = 140.0f;
        float gaugeH = 14.0f;
        SDL_FRect gaugeBounds = { centerX - gaugeW / 2.0f, gaugeY, gaugeW, gaugeH };

        SDL_SetRenderDrawColor(r, 34, 36, 42, 255);
        SDL_RenderFillRect(r, &gaugeBounds);

        float chargePct = machine->batteryCapacity > 0.0f
            ? std::clamp(machine->batteryCharge / machine->batteryCapacity, 0.0f, 1.0f)
            : 0.0f;
        SDL_FRect chargeFill = gaugeBounds;
        chargeFill.w *= chargePct;
        SDL_SetRenderDrawColor(r, 240, 200, 80, 255);
        SDL_RenderFillRect(r, &chargeFill);

        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &gaugeBounds);
    }

    // SDL3 has no filled-circle primitive - approximate with horizontal
    // scanlines. Fine for small UI elements like the crank knob.
    static void drawFilledCircle(SDL_Renderer* r, SDL_FPoint center, float radius) {
        for (float dy = -radius; dy <= radius; dy += 1.0f) {
            float halfWidth = std::sqrt(std::max(0.0f, radius * radius - dy * dy));
            SDL_RenderLine(r, center.x - halfWidth, center.y + dy, center.x + halfWidth, center.y + dy);
        }
    }
};