
#include "rej/core/event_dispatcher.hpp"

#include <utility>

namespace rej {

void EventDispatcher::subscribe(
    EventType type,
    EventCallback callback
)
{
    if (!callback)
    {
        return;
    }

    listeners_[type].push_back(std::move(callback));
}

void EventDispatcher::dispatch(Event& event)
{
    auto iterator = listeners_.find(event.type);

    if (iterator == listeners_.end())
    {
        return;
    }

    // Copy callbacks so subscriptions can change safely
    // without invalidating the active iteration.
    auto callbacks = iterator->second;

    for (auto& callback : callbacks)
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
