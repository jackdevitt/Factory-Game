#pragma once
#include <string>
#include <vector>
#include <algorithm>

template<typename T>
class event {
public:
    const std::string id;

    event(std::string id) : id(id) {}
    virtual ~event() = default;

    void subscribe(T* target) {
        subscribers.push_back(target);
    }

    void unsubscribe(T* target) {
        subscribers.erase(
            std::remove(subscribers.begin(), subscribers.end(), target),
            subscribers.end()
        );
    }

    void invoke(void* data = nullptr) {
        for (T* target : subscribers)
            execute(target, data);
    }

protected:
    virtual void execute(T* target, void* data) = 0;

private:
    std::vector<T*> subscribers;
};