#pragma once

#include <unordered_map>
#include <memory>

#include "event_base.h"

class event_registry {
public:

    static void registerEvent(std::shared_ptr<event_base> e) {
        events[e->id] = e;
    }

    static void invoke(const std::string& id, void* data = nullptr) {
        auto it = events.find(id);
        if (it != events.end()) {
            it->second->invoke(data);
        }
    }

    template<typename T>
    static std::shared_ptr<T> get(const std::string& id) {
        auto it = events.find(id);

        if (it == events.end()) {
            return nullptr;
        }

        return std::dynamic_pointer_cast<T>(
            it->second
        );
    }

private:
    static inline std::unordered_map<std::string, std::shared_ptr<event_base>> events;
};