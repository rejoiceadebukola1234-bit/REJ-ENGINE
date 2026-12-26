#include "rej/core/event_dispatcher.hpp"

namespace rej {

void EventDispatcher::subscribe(
    EventType type,
    EventCallback callback
)
{
    listeners_[type].push_back(callback);
}

void EventDispatcher::dispatch(Event& event)
{
    auto iterator = listeners_.find(event.type);

    if (iterator == listeners_.end())
    {
        return;
    }

    for (auto& callback : iterator->second)
    {
        if (event.handled)
        {
            break;
        }

        callback(event);
    }
}

void EventDispatcher::clear()
{
    listeners_.clear();
}

}