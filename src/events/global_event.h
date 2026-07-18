#pragma once

#include "event_base.h"

class global_event : public event_base {
public:
    global_event(const std::string& id)
        : event_base(id)
    {}

    void invoke(void* data = nullptr) override {
        execute(data);
    }

protected:
    virtual void execute(void* data) = 0;
};