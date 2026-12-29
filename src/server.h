/*
Copyright (c) 2019 Paul Stahr

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef COMMAND_SERVER
#define COMMAND_SERVER

#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "input.h"                    // Destination
#include "query_performance_counter.h" // nanotime_t

constexpr int portno = 2223;

// Display-oriented snapshot of one player's row, mirroring the columns of the
// old web UI's print_table(): place, round, all, time, last, best.
struct RacePlayerStatus {
    std::string name;
    int64_t place = -1; // -1 while the player has not finished
    uint64_t round = 0;
    bool finished = false;
    // Raw microsecond values; std::numeric_limits<nanotime_t>::max() means
    // "no value yet" (sentinel, same as the old print_time()). build_race_status
    // turns the sentinel into JSON null.
    int64_t all = std::numeric_limits<int64_t>::max();
    int64_t time = std::numeric_limits<int64_t>::max();
    std::string last; // already formatted, e.g. "12.34" or "--.--"
    std::string best;
    // Cumulative lap times in µs since race start, one entry per recorded
    // lap (round_times relative to race_start_time). Empty until the first
    // lap is recorded. The web UI derives per-lap splits by differencing.
    std::vector<int64_t> laps;
};

struct RaceStatus {
    bool active = false;
    bool all_finished = false;
    uint64_t rounds = 0;
    // race_start_time - QueryPerformanceCounter() at publish time, in µs.
    // Positive during the countdown, negative once the race started.
    int64_t start_delta = 0;
    // Themed start signal ("Startampel") state, as held in the race data.
    uint64_t start_red_count = 0;
    bool start_all_green = false;
    std::vector<RacePlayerStatus> players;
};

// Thread-safe hand-off point between the racing code (which mutates race_item
// on its own thread) and the web server threads. A publish() copies the whole
// display state under a mutex, bumps a version counter and wakes waiting SSE
// providers.
struct RaceStateStoreImpl;

class RaceStateStore {
  public:
    explicit RaceStateStore(nanotime_t freq = 1);
    ~RaceStateStore();
    RaceStateStore(RaceStateStore const &) = delete;
    RaceStateStore &operator=(RaceStateStore const &) = delete;

    void set_frequency(nanotime_t freq);
    nanotime_t frequency() const;

    uint64_t publish(RaceStatus const &status);
    RaceStatus snapshot() const;
    std::string status_json() const;
    uint64_t version() const;

    // Blocks until the version differs from last_seen or timeout elapses.
    // Returns the new version, or UINT64_MAX on timeout / shutdown.
    uint64_t wait_version(uint64_t last_seen, std::chrono::seconds timeout) const;
    bool is_shutting_down() const;
    void shutdown();

  private:
    std::unique_ptr<RaceStateStoreImpl> impl_;
};

struct WebServerImpl;

// Small HTTP/JSON/SSE server built on cpp-httplib:
//   GET  /api/status          current race status as JSON
//   POST /api/control         body = command name (up/down/left/right/enter/
//                             escape|back/sensor1-4/nsensor1-4)
//   GET  /api/events          Server-Sent Events stream of status JSON
//   everything else            static files from the html/ directory
class WebServer {
  public:
    using CommandHandler = std::function<void(Destination)>;

    WebServer();
    ~WebServer();
    WebServer(WebServer const &) = delete;
    WebServer &operator=(WebServer const &) = delete;

    void setCommandHandler(CommandHandler handler);
    void setRaceStore(RaceStateStore *store);
    void start(); // non-blocking, spawns the listen thread
    void stop();

  private:
    std::unique_ptr<WebServerImpl> impl_;
};

#endif