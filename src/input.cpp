#include "input.h"
    
#include <algorithm>
template<typename T, typename... U>
size_t getAddress(std::function<T(U...)> f) {
    typedef T(fnType)(U...);
    fnType ** fnPointer = f.template target<fnType*>();
    if (fnPointer == nullptr)
    {
        return 0;
    }
    return (size_t) *fnPointer;
}

bool operator == (std::function<void (InputEvent const &)> f, std::function<void (InputEvent const &)> g)
{
    return getAddress(f) == getAddress(g);
}

void InputHandler::register_callback(std::function<void (InputEvent const &)> callback)
{
    callbacks.push_back(callback);
}

bool InputHandler::is_valid()
{
    return _is_valid;
}

void InputHandler::unregister_callback(std::function<void (InputEvent const &)> callback)
{
    callbacks.erase(std::remove(callbacks.begin(), callbacks.end(), callback), callbacks.end());
}

InputEvent InputHandler::wait_for_event()
{
    std::unique_lock<std::mutex> lck(mtx);
    // Wait until an event has actually been queued. The predicate makes the
    // wait immune to spurious wakeups and to events that were stored while
    // this thread was not yet blocked (which were previously lost).
    cv.wait(lck,[this]{ return event_pending; });
    event_pending = false;
    return last_event;
}

void InputHandler::discard_pending_events()
{
    std::unique_lock<std::mutex> lck(mtx);
    event_pending = false;
}

void InputHandler::call(InputEvent const & event)
{
    std::unique_lock<std::mutex> lck(mtx);
    last_event = event;
    event_pending = true;
    cv.notify_all();
    for (std::function<void (InputEvent const &)> & callback : callbacks)
    {
        callback(event);
    }
}

void InputHandler::destroy()
{
    _is_valid = false;
}
