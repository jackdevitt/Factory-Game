#pragma once

#include <string>

class event_base {
public:
    const std::string id;

    event_base(const std::string& id)
        : id(id)
    {}

    virtual ~event_base() = default;

    virtual void invoke(void* data = nullptr) = 0;
};