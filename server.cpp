// server.cpp: a thin HTTP layer around your engine.
// Every URL calls one of YOUR functions, then replies with snapshot(circuit).
// Needs httplib.h (cpp-httplib) in the same folder.

#include "httplib.h"
#include "commands.h"
#include "format.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <map>
#include <mutex>
#include <random>
#include <string>
#include <vector>

static int intParam(const httplib::Request& req, const char* name, int fallback) {
    if (!req.has_param(name)) return fallback;
    try { return std::stoi(req.get_param_value(name)); }
    catch (...) { return fallback; }
}

static bool parseType(const std::string& s, GateType& out) {
    if (s == "AND")    { out = GateType::AND;    return true; }
    if (s == "OR")     { out = GateType::OR;     return true; }
    if (s == "NOT")    { out = GateType::NOT;    return true; }
    if (s == "NAND")   { out = GateType::NAND;   return true; }
    if (s == "NOR")    { out = GateType::NOR;    return true; }
    if (s == "XOR")    { out = GateType::XOR;    return true; }
    if (s == "XNOR")   { out = GateType::XNOR;   return true; }
    if (s == "SWITCH") { out = GateType::SWITCH; return true; }
    return false;
}

static bool parseState(const std::string& s, PinState& out) {
    if (s == "LOW")       { out = PinState::LOW;       return true; }
    if (s == "HIGH")      { out = PinState::HIGH;      return true; }
    if (s == "UNDEFINED") { out = PinState::UNDEFINED; return true; }
    return false;
}

// ---------- One circuit per visitor ----------
// Each browser gets a random id in a cookie called "sid", and the server keeps
// one Circuit per id. Visitors can't see or edit each other's work.
// Circuits nobody has touched for a while are thrown away so memory stays small.

static std::string cookieValue(const httplib::Request& req, const std::string& name) {
    const std::string header = req.get_header_value("Cookie");   // e.g. "a=1; sid=abc; b=2"
    size_t pos = 0;
    while (pos < header.size()) {
        size_t end = header.find(';', pos);
        if (end == std::string::npos) end = header.size();
        std::string part = header.substr(pos, end - pos);
        size_t start = part.find_first_not_of(' ');
        if (start != std::string::npos) part = part.substr(start);
        if (part.compare(0, name.size() + 1, name + "=") == 0) return part.substr(name.size() + 1);
        pos = end + 1;
    }
    return "";
}

static std::string randomId() {
    std::random_device rd;                       // OS-level randomness, so ids can't be guessed
    const char* hex = "0123456789abcdef";
    std::string id;
    for (int i = 0; i < 32; i++) id += hex[rd() % 16];
    return id;
}

class Sessions {
public:
    // Call this while holding the server mutex. Finds this visitor's circuit,
    // or creates a fresh one and tells the browser its new id.
    Circuit& get(const httplib::Request& req, httplib::Response& res) {
        const auto now = std::chrono::steady_clock::now();
        dropIdle(now);

        std::string id = cookieValue(req, "sid");
        auto it = id.empty() ? map_.end() : map_.find(id);
        if (it == map_.end()) {
            if (map_.size() >= kMaxSessions) dropOldest();
            id = randomId();
            it = map_.emplace(id, Session{}).first;
            const bool https = req.get_header_value("X-Forwarded-Proto") == "https";   // Render sits behind https
            res.set_header("Set-Cookie", "sid=" + id + "; Path=/; Max-Age=86400; HttpOnly; SameSite=Lax" +
                                         (https ? "; Secure" : ""));
        }
        it->second.lastUsed = now;
        return it->second.circuit;
    }

private:
    struct Session {
        Circuit circuit;
        std::chrono::steady_clock::time_point lastUsed;
    };
    static constexpr size_t kMaxSessions = 200;
    static constexpr std::chrono::hours kIdleLimit{2};

    void dropIdle(std::chrono::steady_clock::time_point now) {
        for (auto it = map_.begin(); it != map_.end();) {
            if (now - it->second.lastUsed > kIdleLimit) it = map_.erase(it);
            else ++it;
        }
    }
    void dropOldest() {
        auto oldest = map_.begin();
        for (auto it = map_.begin(); it != map_.end(); ++it)
            if (it->second.lastUsed < oldest->second.lastUsed) oldest = it;
        if (oldest != map_.end()) map_.erase(oldest);
    }

    std::map<std::string, Session> map_;
};

int main() {
    Sessions sessions;
    std::mutex m;   // the server handles requests on several threads; one at a time touches any circuit
    httplib::Server svr;

    // Each handler: lock, find this visitor's circuit, run one command, reply with the new snapshot.
    auto circuitFor = [&](const httplib::Request& req, httplib::Response& res) -> Circuit& {
        return sessions.get(req, res);
    };
    auto reply = [&](httplib::Response& res, const Circuit& c) {
        res.set_header("Cache-Control", "no-store");   // every visitor's snapshot is private; never cache it
        res.set_content(snippet(c), "application/json");
    };

    svr.Get("/state", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        reply(res, c);
    });

    svr.Get("/addGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        GateType t;
        if (parseType(req.get_param_value("type"), t))
            addGate(c, t, intParam(req, "x", 0), intParam(req, "y", 0), intParam(req, "pins", 2));
        reply(res, c);
    });

    svr.Get("/connect", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        connect(c, intParam(req, "from", -1), intParam(req, "to", -1), intParam(req, "pin", -1));
        reply(res, c);
    });

    svr.Get("/disconnect", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        disconnect(c, intParam(req, "wire", -1));
        reply(res, c);
    });

    svr.Get("/deleteGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        deleteGate(c, intParam(req, "id", -1));
        reply(res, c);
    });

    svr.Get("/setSwitch", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        PinState v;
        if (parseState(req.get_param_value("value"), v))
            setSwitch(c, intParam(req, "id", -1), v);
        reply(res, c);
    });

    // Moving a gate only changes its x and y; the logic is untouched.
    svr.Get("/moveGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        auto it = c.gates.find(intParam(req, "id", -1));
        if (it != c.gates.end()) {
            it->second.pos.first = intParam(req, "x", it->second.pos.first);
            it->second.pos.second = intParam(req, "y", it->second.pos.second);
        }
        reply(res, c);
    });

    // Wipes the whole circuit. deleteGate already cascades wire cleanup,
    // so clearing is just deleting every gate.
    svr.Get("/clear", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        Circuit& c = circuitFor(req, res);
        std::vector<int> ids;
        for (const auto& [id, g] : c.gates) ids.push_back(id);
        for (int id : ids) deleteGate(c, id);
        reply(res, c);
    });

    // Serves web/index.html alongside the API.
    svr.set_mount_point("/", "./web");

    // Cloud hosts (Render, Railway, etc.) assign a port via $PORT and expect
    // the server to listen on 0.0.0.0. Locally, with no PORT set, this still
    // runs on 127.0.0.1:8080 exactly as before.
    const char* portEnv = std::getenv("PORT");
    int port = portEnv ? std::atoi(portEnv) : 8080;
    const char* host = portEnv ? "0.0.0.0" : "127.0.0.1";

    std::cout << "Listening on " << host << ":" << port << " (Ctrl+C to stop)\n";
    svr.listen(host, port);
    return 0;
}
