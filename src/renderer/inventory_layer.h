// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"
#include "renderer/panels/panel.h"
#include "renderer/panels/inventory_grid_panel.h"
#include "renderer/panels/machine_panel.h"
#include "entities/buildings/machines/machine.h"
#include "core/game_state.h"
#include <SDL3/SDL_ttf.h>
#include <any>
#include <memory>
#include <vector>

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1;
    }

    void onInit(const std::vector<std::any>& args) override {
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
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        SDL_SetRenderDrawColor(r, 0, 0, 0, 190);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);

        const float margin = 40.0f;
        SDL_FRect contentArea = {
            margin, margin,
            WINDOW_WIDTH - margin * 2.0f,
            WINDOW_HEIGHT - margin * 2.0f
        };

        if (panels.size() == 1) {
            panels[0]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Full);
        } else if (panels.size() == 2) {
            panels[0]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Left);
            panels[1]->draw(r, contentArea, button, mouseX, mouseY, PanelSide::Right);
        }

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }

private:
    std::vector<std::unique_ptr<Panel>> panels;

    Uint8 button;
    float mouseX;
    float mouseY;
};