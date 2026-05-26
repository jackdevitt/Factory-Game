#pragma once

#include <vector>
#include <algorithm>

#include "event_base.h"

class entity;

class subscriber_event : public event_base {
public:
    subscriber_event(const std::string& id)
        : event_base(id)
    {}

    void subscribe(entity* e) {
        subscribers.push_back(e);
    }

    void unsubscribe(entity* e) {
        subscribers.erase(
            std::remove(
                subscribers.begin(),
                subscribers.end(),
                e
            ),
            subscribers.end()
        );
    }

    void invoke(void* data = nullptr) override {
        for (entity* e : subscribers) {
            execute(e, data);
        }
    }

protected:
    virtual void execute(
        entity* e,
        void* data
    ) = 0;

private:
    std::vector<entity*> subscribers;
};