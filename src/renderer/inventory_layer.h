// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"
#include "renderer/panels/panel.h"
#include "renderer/panels/inventory_grid_panel.h"
#include "renderer/panels/machine_panel.h"
#include "entities/buildings/machines/machine.h"
#include "core/game_state.h"
#include "items/item.h"
#include "assets/sprite/sprite_registry.h"
#include "assets/font/font_registry.h"
#include <SDL3/SDL_ttf.h>
#include <any>
#include <memory>
#include <vector>

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1;
    }

    void onInit(const std::vector<std::any>& args) override {
        clearDrag();

        if (args.empty()) {
            showPanels(std::make_unique<InventoryGridPanel>());
            return;
        }

        const auto* machinePtr = std::any_cast<Machine*>(&args[0]);
        if (!machinePtr || !*machinePtr) {
            SDL_Log("InventoryLayer::onInit expected a Machine* argument");
            showPanels(std::make_unique<InventoryGridPanel>());
            return;
        }

        showPanels(
            std::make_unique<InventoryGridPanel>(),
            std::make_unique<MachinePanel>(*machinePtr)
        );
    }

    void showPanels(std::unique_ptr<Panel> first, std::unique_ptr<Panel> second = nullptr) {
        panels.clear();
        panels.push_back(std::move(first));
        if (second) panels.push_back(std::move(second));
    }

    void handleMouseMotion(float mouseX, float mouseY) override {
        this->mouseX = mouseX;
        this->mouseY = mouseY;
    }

    void handleMouseButton(Uint8 button, float mouseX, float mouseY) override {
        this->button = button;
        this->mouseX = mouseX;
        this->mouseY = mouseY;

        if (button == SDL_BUTTON_LEFT) {
            pickUpAt(mouseX, mouseY);
        }
    }

    void handleMouseButtonUp(Uint8 button, float mouseX, float mouseY) override {
        this->mouseX = mouseX;
        this->mouseY = mouseY;
        this->button = 0;

        if (button == SDL_BUTTON_LEFT && draggedItem) {
            attemptDrop();
        }
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        SDL_SetRenderDrawColor(r, 0, 0, 0, 190);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);

        SDL_FRect contentArea = getContentArea();

        if (panels.size() == 1) {
            panels[0]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Full);
        } else if (panels.size() == 2) {
            panels[0]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Left);
            panels[1]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Right);
        }

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        drawDraggedItem(r);
    }

private:
    std::vector<std::unique_ptr<Panel>> panels;

    Uint8 button;
    float mouseX;
    float mouseY;

    std::shared_ptr<Item> draggedItem = nullptr;
    int draggedAmount = 0;
    SlotRef draggedFrom{ nullptr, -1 };

    static constexpr float kDragIconSize = 48.0f;

    static SDL_FRect getContentArea() {
        const float margin = 40.0f;
        return {
            margin, margin,
            WINDOW_WIDTH - margin * 2.0f,
            WINDOW_HEIGHT - margin * 2.0f
        };
    }

    SlotRef findSlotUnderMouse(float x, float y) {
        SDL_FRect contentArea = getContentArea();

        if (panels.size() == 1) {
            return panels[0]->findSlot(contentArea, PanelSide::Full, x, y);
        } else if (panels.size() == 2) {
            SlotRef slot = panels[0]->findSlot(contentArea, PanelSide::Left, x, y);
            if (slot.isValid()) return slot;
            return panels[1]->findSlot(contentArea, PanelSide::Right, x, y);
        }
        return SlotRef{ nullptr, -1 };
    }

    void pickUpAt(float x, float y) {
        if (draggedItem) return;

        SlotRef slot = findSlotUnderMouse(x, y);
        if (!slot.isValid()) return;

        std::optional<std::shared_ptr<Item>> itemPtr = slot.inventory->itemAt(slot.index);
        if (!itemPtr || !*itemPtr) return;

        int amount = (*itemPtr)->quantity;
        slot.inventory->removeFromSlot(slot.index, amount);

        draggedItem = *itemPtr;
        draggedItem->quantity = amount;
        draggedAmount = amount;
        draggedFrom = slot;
    }

    void attemptDrop() {
        SlotRef target = findSlotUnderMouse(mouseX, mouseY);

        if (!target.isValid() || !target.inventory->allowManualInsertion) {
            returnToOrigin();
            clearDrag();
            return;
        }

        if (target.inventory == draggedFrom.inventory && target.index == draggedFrom.index) {
            target.inventory->placeInSlot(target.index, draggedItem);
            clearDrag();
            return;
        }

        std::optional<std::shared_ptr<Item>> existing = target.inventory->itemAt(target.index);

        if (!existing || !*existing) {
            target.inventory->placeInSlot(target.index, draggedItem);
            clearDrag();
            return;
        }

        if ((*existing)->id != draggedItem->id) {
            returnToOrigin();
            clearDrag();
            return;
        }

        int leftover = target.inventory->mergeIntoSlot(target.index, draggedItem);
        draggedAmount = leftover;
        if (leftover > 0) {
            returnToOrigin();
        }
        clearDrag();
    }

    void returnToOrigin() {
        if (!draggedFrom.inventory || draggedAmount <= 0) return;

        bool placed = draggedFrom.inventory->placeInSlot(draggedFrom.index, draggedItem);
        if (!placed) {
            draggedFrom.inventory->addItem(draggedItem->id, draggedAmount);
        }
    }

    void clearDrag() {
        draggedItem = nullptr;
        draggedAmount = 0;
        draggedFrom = SlotRef{ nullptr, -1 };
    }

    void drawDraggedItem(SDL_Renderer* r) {
        if (!draggedItem) return;

        auto& sprite = sprite_registry::get(draggedItem->id);
        SDL_FRect iconRect = {
            mouseX - kDragIconSize / 2.0f,
            mouseY - kDragIconSize / 2.0f,
            kDragIconSize, kDragIconSize
        };

        if (sprite.texture) {
            SDL_RenderTexture(r, sprite.texture, nullptr, &iconRect);
        }

        std::string qty = "x" + std::to_string(draggedAmount);
        font_registry::drawTextRight(r, "ui_small", qty,
            iconRect.x + kDragIconSize - 4.0f, iconRect.y + kDragIconSize - 4.0f);
    }
};