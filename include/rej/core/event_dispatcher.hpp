#pragma once

#include "rej/core/event.hpp"

#include <functional>
#include <unordered_map>
#include <vector>

namespace rej {

class EventDispatcher
{
public:
    using EventCallback = std::function<void(Event&)>;

    void subscribe(EventType type, EventCallback callback);

    void dispatch(Event& event);

    void clear();

private:
    std::unordered_map<EventType, std::vector<EventCallback>> listeners_;
};

}