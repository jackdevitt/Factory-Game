#pragma once
#include <unordered_map>
#include <memory>
#include <string>
#include "event.h"

class event_registry {
public:
    static void registerEvent(const std::string& id, std::shared_ptr<void> e) {
        events[id] = e;
    }

    template<typename T>
    static std::shared_ptr<event<T>> get(const std::string& id) {
        auto it = events.find(id);
        if (it == events.end()) return nullptr;
        return std::static_pointer_cast<event<T>>(it->second);
    }

    template<typename T>
    static void invoke(const std::string& id, void* data = nullptr) {
        auto e = get<T>(id);
        if (e) e->invoke(data);
    }

private:
    static inline std::unordered_map<std::string, std::shared_ptr<void>> events;
};