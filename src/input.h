#ifndef INPUT_H
#define INPUT_H

#include <mutex>
#include <condition_variable>
#include <functional>
#include "performance_counter.h"

enum Destination {DLEFT, DRIGHT, DUP, DDOWN, DENTER, DBACK, DSENSOR0, DSENSOR1, DSENSOR2, DSENSOR3, DNSENSOR0, DNSENSOR1, DNSENSOR2, DNSENSOR3, DUNDEF, DCLICK};

class InputEvent
{
public:
    Destination _dest;
    nanotime_t _when;
    int _x, _y;  // screen coordinates for pointer events (DCLICK), -1 otherwise
private:
    
    public:
        InputEvent(Destination dest_, nanotime_t when_, int x_ = -1, int y_ = -1) : _dest(dest_), _when(when_), _x(x_), _y(y_){}
        InputEvent(Destination dest_, int x_ = -1, int y_ = -1) : _dest(dest_), _when(QueryPerformanceCounter()), _x(x_), _y(y_){}
};

class InputHandler
{
private:
    std::mutex mtx;
    bool _is_valid;
    std::condition_variable cv;
    std::vector<std::function<void (InputEvent const &)> > callbacks;
    InputEvent last_event;
    bool event_pending;
public:
    InputHandler() : _is_valid(true),last_event(DUNDEF, 0),event_pending(false){}
    
    void register_callback(std::function<void (InputEvent const &)> callback);
    
    bool is_valid();
    
    void unregister_callback(std::function<void (InputEvent const &)> callback);
    
    InputEvent wait_for_event();
    
    // Drop the events queued by call() while no screen was waiting for one.
    // Callback-driven screens (the race display) never drain the queue, so
    // events that arrive during them (e.g. the back press that ends the race)
    // would otherwise be misread as a second navigation step by the next screen.
    void discard_pending_events();
    
    void call(InputEvent const & event);
    
    void destroy();
};

bool operator == (std::function<void (InputEvent const &)> f, std::function<void (InputEvent const &)> g);

#endif
