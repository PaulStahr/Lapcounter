#include "server.h"

#include <httplib.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <sstream>
#include <thread>

using namespace std::chrono_literals;

namespace {

// ---------------------------------------------------------------------------
// Command parsing
// ---------------------------------------------------------------------------

Destination parse_command(std::string const & cmd) {
    if (cmd.empty())
        return DUNDEF;
    if (cmd.compare(0, std::min<size_t>(cmd.size(), 6), "sensor") == 0) {
        if (cmd.size() == 7 && cmd[6] >= '1' && cmd[6] <= '4')
            return static_cast<Destination>(DSENSOR0 + (cmd[6] - '1'));
        return DUNDEF;
    }
    if (cmd == "nsensor1") return DNSENSOR0;
    if (cmd == "nsensor2") return DNSENSOR1;
    if (cmd == "nsensor3") return DNSENSOR2;
    if (cmd == "nsensor4") return DNSENSOR3;
    if (cmd == "up") return DUP;
    if (cmd == "down") return DDOWN;
    if (cmd == "left") return DLEFT;
    if (cmd == "right") return DRIGHT;
    if (cmd == "enter") return DENTER;
    if (cmd == "escape" || cmd == "back") return DBACK;
    return DUNDEF;
}

std::string trim_lower(std::string s) {
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    s.erase(std::remove_if(s.begin(), s.end(),
                           [&](unsigned char c) { return !not_space(c); }),
            s.end());
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) {
                       return static_cast<char>(std::tolower(c));
                   });
    return s;
}

std::string escape_json(const std::string & s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x",
                                  static_cast<unsigned char>(c));
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// RaceStateStore storage
// ---------------------------------------------------------------------------

} // namespace

struct RaceStateStoreImpl {
    explicit RaceStateStoreImpl(nanotime_t freq)
        : version(0), frequency(freq), active(false), all_finished(false),
          rounds(0), start_delta(0), start_red_count(0), start_all_green(false),
          shutdown(false) {}

    mutable std::mutex mtx;
    std::condition_variable cv;

    uint64_t version;
    nanotime_t frequency;
    bool active;
    bool all_finished;
    uint64_t rounds;
    nanotime_t start_delta; // race_start_time - QPC_now at publish
    uint64_t start_red_count;
    bool start_all_green;
    bool shutdown;
    std::string cached_status;
    std::vector<RacePlayerStatus> players;
};

namespace {

std::string build_race_status(std::vector<RacePlayerStatus> const & players,
                              uint64_t rounds, bool all_finished,
                              nanotime_t start_delta, nanotime_t frequency,
                              uint64_t start_red_count = 0,
                              bool start_all_green = false,
                              bool active = true) {
    std::ostringstream out;
    out << "{\"active\":" << (active ? "true" : "false") << ","
        << "\"all_finished\":" << (all_finished ? "true" : "false") << ","
        << "\"rounds\":" << rounds << ","
        << "\"frequency\":" << frequency << ","
        << "\"start_delta\":" << start_delta << ","
        << "\"start_red_count\":" << start_red_count << ","
        << "\"start_all_green\":" << (start_all_green ? "true" : "false") << ","
        << "\"players\":[";
    for (size_t i = 0; i < players.size(); ++i) {
        if (i) out << ',';
        RacePlayerStatus const & p = players[i];
        out << "{\"name\":\"" << escape_json(p.name) << "\","
            << "\"place\":" << p.place << ","
            << "\"round\":" << p.round << ","
            << "\"finished\":" << (p.finished ? "true" : "false") << ","
            << "\"all\":" << (p.all == std::numeric_limits<int64_t>::max()
                                  ? "null"
                                  : std::to_string(p.all))
            << ","
            << "\"time\":" << (p.time == std::numeric_limits<int64_t>::max()
                                   ? "null"
                                   : std::to_string(p.time))
            << ","
            << "\"last\":\"" << escape_json(p.last) << "\","
            << "\"best\":\"" << escape_json(p.best) << "\","
            << "\"laps\":[";
        for (size_t j = 0; j < p.laps.size(); ++j) {
            if (j) out << ',';
            out << p.laps[j];
        }
        out << "]}";
    }
    out << "]}";
    return out.str();
}

} // namespace

RaceStateStore::RaceStateStore(nanotime_t freq)
    : impl_(new RaceStateStoreImpl(freq)) {}
RaceStateStore::~RaceStateStore() = default;

nanotime_t RaceStateStore::frequency() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->frequency;
}

uint64_t RaceStateStore::version() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->version;
}

void RaceStateStore::set_frequency(nanotime_t freq) {
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        if (impl_->frequency == freq)
            return;
        impl_->frequency = freq;
        ++impl_->version;
    }
    impl_->cv.notify_all();
}

uint64_t RaceStateStore::publish(RaceStatus const & status) {
    uint64_t v;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->active = status.active;
        impl_->all_finished = status.all_finished;
        impl_->rounds = status.rounds;
        impl_->start_delta = status.start_delta;
        impl_->start_red_count = status.start_red_count;
        impl_->start_all_green = status.start_all_green;
        impl_->players = status.players;
        impl_->cached_status = build_race_status(status.players, status.rounds,
                                                 status.all_finished,
                                                 status.start_delta,
                                                 impl_->frequency,
                                                 status.start_red_count,
                                                 status.start_all_green,
                                                 status.active);
        v = ++impl_->version;
    }
    impl_->cv.notify_all();
    return v;
}

RaceStatus RaceStateStore::snapshot() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    RaceStatus status;
    status.active = impl_->active;
    status.all_finished = impl_->all_finished;
    status.rounds = impl_->rounds;
    status.start_delta = impl_->start_delta;
    status.start_red_count = impl_->start_red_count;
    status.start_all_green = impl_->start_all_green;
    status.players = impl_->players;
    return status;
}

std::string RaceStateStore::status_json() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->cached_status;
}

uint64_t RaceStateStore::wait_version(uint64_t last_seen,
                                       std::chrono::seconds timeout) const {
    std::unique_lock<std::mutex> lock(impl_->mtx);
    if (impl_->shutdown)
        return UINT64_MAX;
    impl_->cv.wait_for(lock, timeout, [&]() {
        return impl_->shutdown || impl_->version != last_seen;
    });
    if (impl_->shutdown)
        return UINT64_MAX;
    if (impl_->version == last_seen)
        return UINT64_MAX; // timeout, no change
    return impl_->version;
}

bool RaceStateStore::is_shutting_down() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->shutdown;
}

void RaceStateStore::shutdown() {
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        if (impl_->shutdown)
            return;
        impl_->shutdown = true;
    }
    impl_->cv.notify_all();
}

// ---------------------------------------------------------------------------
// WebServer
// ---------------------------------------------------------------------------

struct WebServerImpl {
    httplib::Server svr;
    WebServer::CommandHandler command_handler;
    RaceStateStore * store = nullptr;
    std::thread listen_thread;
    std::atomic<bool> running{false};
};

WebServer::WebServer() : impl_(new WebServerImpl) {}

WebServer::~WebServer() { stop(); }

void WebServer::setCommandHandler(CommandHandler handler) {
    impl_->command_handler = std::move(handler);
}

void WebServer::setRaceStore(RaceStateStore * store) {
    impl_->store = store;
}

void WebServer::start() {
    if (impl_->running.exchange(true))
        return;

    // Serve the frontend from the html/ directory. main.cpp chdirs to the
    // resource directory before start(), so the relative path works.
    impl_->svr.set_base_dir("html", "/");

    impl_->svr.Get(R"(/api/status)", [this](const httplib::Request &,
                                             httplib::Response & res) {
        RaceStatus status;
        if (impl_->store)
            status = impl_->store->snapshot();
        res.set_content(build_race_status(status.players, status.rounds,
                                           status.all_finished,
                                           status.start_delta,
                                           impl_->store ? impl_->store->frequency()
                                                       : 1,
                                           status.start_red_count,
                                           status.start_all_green,
                                           status.active),
                        "application/json");
    });

    impl_->svr.Post(R"(/api/control)", [this](const httplib::Request & req,
                                               httplib::Response & res) {
        std::string cmd = trim_lower(req.body);
        Destination dest = parse_command(cmd);
        if (dest == DUNDEF) {
            res.status = 400;
            res.set_content("unknown command", "text/plain");
            return;
        }
        if (impl_->command_handler)
            impl_->command_handler(dest);
        res.set_content("ok", "text/plain");
    });

    impl_->svr.Get(R"(/api/events)", [this](const httplib::Request &,
                                              httplib::Response & res) {
        if (!impl_->store) {
            res.status = 503;
            res.set_content("no race state", "text/plain");
            return;
        }
        RaceStateStore * store = impl_->store;
        // Per-connection state: heap-allocated, kept alive by the shared_ptr
        // copies captured in the provider/releaser lambdas below.
        auto state = std::make_shared<uint64_t>(store->version());
        res.set_chunked_content_provider(
            "text/event-stream",
            [state, store](size_t, httplib::DataSink & sink) {
                if (!sink.is_writable())
                    return false; // client went away
                uint64_t v = store->wait_version(*state, 1s);
                if (store->is_shutting_down())
                    return false;
                if (v != UINT64_MAX) {
                    *state = v;
                    std::string payload = store->status_json();
                    std::string frame = "data: " + payload + "\n\n";
                    sink.write(frame.data(), frame.size());
                    return true; // keep the stream open
                }
                sink.write(":\n\n", 3); // heartbeat comment
                return true;
            },
            [](bool) {}); // state dies with the captured shared_ptrs
    });

    impl_->listen_thread = std::thread([this]() {
        if (!impl_->svr.listen("0.0.0.0", portno)) {
            std::fprintf(stderr, "WebServer: could not bind port %d\n", portno);
        }
        impl_->running = false;
    });
}

void WebServer::stop() {
    if (!impl_->running.exchange(false))
        return;
    if (impl_->store)
        impl_->store->shutdown(); // wake blocked SSE providers
    impl_->svr.stop();
    if (impl_->listen_thread.joinable())
        impl_->listen_thread.join();
}