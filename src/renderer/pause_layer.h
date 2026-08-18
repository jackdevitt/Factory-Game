// File: src/renderer/pause_layer.h
#pragma once

#include "renderer/layer.h"
#include "assets/font/font_registry.h"
#include "core/game_state.h"
#include "events/event_registry.h"
#include "systems/map_creator_system.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_ttf.h>

#include <any>
#include <cmath>
#include <string>
#include <vector>

struct PauseLayer : Layer {
    PauseLayer() {
        order = 2;
    }

    enum class PausePage {
        Main,
        Settings
    };

    enum class MenuAction {
        Resume,
        OpenSettings,
        ToggleMapCreator,
        Back,
        ExitToTitle,
        ExitGame
    };

    struct MenuItem {
        std::string label;
        MenuAction action = MenuAction::Resume;
    };

    struct LayoutItem {
        const MenuItem* item = nullptr;
        float drawX = 0.0f;
        float drawY = 0.0f;
        int textW = 0;
        int textH = 0;
        float alpha = 1.0f;
        bool hovered = false;
    };

    float openTimer = 0.0f;

    const float ITEM_SPACING = 70.0f;
    const float ANIM_DURATION = 0.3f;
    const float ANIM_STAGGER = 0.08f;
    const float ANIM_SLIDE = 30.0f;

    void onInit(const std::vector<std::any>& args) override {
        (void)args;
        game_state::paused = true;
        setPage(PausePage::Main);
    }

    void onExit(const std::vector<std::any>& args) override {
        (void)args;
        game_state::paused = false;
        setPage(PausePage::Main);
    }

    void handleMouseButton(Uint8 button, float mouseX, float mouseY) override {
        if (button != SDL_BUTTON_LEFT) {
            return;
        }

        for (const auto& layout : layoutMenuItems(mouseX, mouseY)) {
            if (layout.hovered && layout.item) {
                activate(layout.item->action);
                return;
            }
        }
    }

    bool handleEscape() {
        if (currentPage == PausePage::Settings) {
            setPage(PausePage::Main);
            return true;
        }
        return false;
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;

        float mouseX = 0.0f;
        float mouseY = 0.0f;
        SDL_GetMouseState(&mouseX, &mouseY);

        const float dt = 1.0f / 60.0f;
        openTimer += dt;

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 180);
        SDL_FRect bg = {0, 0, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        if (currentPage == PausePage::Settings) {
            font_registry::drawText(
                r,
                "ui",
                "Settings",
                WINDOW_WIDTH / 2.0f,
                (WINDOW_HEIGHT / 2.0f) - 130.0f,
                SDL_Color{180, 180, 180, 255}
            );
        }

        for (const auto& layout : layoutMenuItems(mouseX, mouseY)) {
            const SDL_Color color = layout.hovered
                ? SDL_Color{120, 180, 255, static_cast<Uint8>(layout.alpha * 255)}
                : SDL_Color{220, 220, 220, static_cast<Uint8>(layout.alpha * 255)};

            font_registry::drawText(r, "ui_large", layout.item->label, layout.drawX, layout.drawY, color);
        }
    }

private:
    PausePage currentPage = PausePage::Main;
    std::vector<MenuItem> items;

    void setPage(PausePage page) {
        currentPage = page;
        rebuildItems();
        openTimer = 0.0f;
    }

    void rebuildItems() {
        items.clear();

        if (currentPage == PausePage::Main) {
            items.push_back({"Resume", MenuAction::Resume});
            items.push_back({"Settings", MenuAction::OpenSettings});
            items.push_back({"Exit to Title", MenuAction::ExitToTitle});
            items.push_back({"Exit Game", MenuAction::ExitGame});
            return;
        }

        const char* toggleLabel = map_creator_system::isEnabled()
            ? "Map Creator: On"
            : "Map Creator: Off";
        items.push_back({toggleLabel, MenuAction::ToggleMapCreator});
        items.push_back({"Back", MenuAction::Back});
    }

    std::vector<LayoutItem> layoutMenuItems(float mouseX, float mouseY) {
        std::vector<LayoutItem> layout;
        layout.reserve(items.size());

        const float centerX = WINDOW_WIDTH / 2.0f;
        const float totalH = static_cast<float>(items.size()) * ITEM_SPACING;
        const float startY = (WINDOW_HEIGHT - totalH) / 2.0f;

        TTF_Font* font = font_registry::get("ui_large");

        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            float staggeredTime = openTimer - i * ANIM_STAGGER;
            if (staggeredTime < 0.0f) {
                staggeredTime = 0.0f;
            }

            float t = staggeredTime / ANIM_DURATION;
            if (t > 1.0f) {
                t = 1.0f;
            }

            const float eased = 1.0f - std::pow(1.0f - t, 3.0f);
            const float slideOffset = ANIM_SLIDE * (1.0f - eased);
            const float alpha = eased;

            const float itemY = startY + i * ITEM_SPACING;
            const float drawX = centerX;
            const float drawY = itemY + slideOffset;

            int textW = 0;
            int textH = 0;
            if (font) {
                TTF_GetStringSize(font, items[static_cast<size_t>(i)].label.c_str(), 0, &textW, &textH);
            }

            const bool hovered = mouseX >= drawX - textW / 2.0f &&
                mouseX <= drawX + textW / 2.0f &&
                mouseY >= drawY - textH / 2.0f &&
                mouseY <= drawY + textH / 2.0f;

            layout.push_back(LayoutItem{
                &items[static_cast<size_t>(i)],
                drawX,
                drawY,
                textW,
                textH,
                alpha,
                hovered
            });
        }

        return layout;
    }

    void activate(MenuAction action) {
        switch (action) {
            case MenuAction::Resume:
                event_registry::invoke("toggle_pause");
                return;
            case MenuAction::OpenSettings:
                setPage(PausePage::Settings);
                return;
            case MenuAction::ToggleMapCreator:
                if (map_creator_system::isEnabled()) {
                    map_creator_system::exit();
                } else {
                    map_creator_system::enter();
                }
                rebuildItems();
                return;
            case MenuAction::Back:
                setPage(PausePage::Main);
                return;
            case MenuAction::ExitToTitle:
                return;
            case MenuAction::ExitGame:
                game_state::running = false;
                return;
        }
    }
};
