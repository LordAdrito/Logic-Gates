// server.cpp: a thin HTTP layer around your engine.
// Every URL calls one of YOUR functions, then replies with snapshot(circuit).
// Needs httplib.h (cpp-httplib) in the same folder.

#include "httplib.h"
#include "commands.h"
#include "format.h"
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>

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

int main() {
    Circuit c;
    std::mutex m;   // the server handles requests on several threads; one at a time touches the circuit
    httplib::Server svr;

    // Each handler: lock, run one command, reply with the new snapshot.
    auto reply = [&](httplib::Response& res) {
        res.set_content(snippet(c), "application/json");
    };

    svr.Get("/state", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        reply(res);
    });

    svr.Get("/addGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        GateType t;
        if (parseType(req.get_param_value("type"), t))
            addGate(c, t, intParam(req, "x", 0), intParam(req, "y", 0), intParam(req, "pins", 2));
        reply(res);
    });

    svr.Get("/connect", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        connect(c, intParam(req, "from", -1), intParam(req, "to", -1), intParam(req, "pin", -1));
        reply(res);
    });

    svr.Get("/disconnect", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        disconnect(c, intParam(req, "wire", -1));
        reply(res);
    });

    svr.Get("/deleteGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        deleteGate(c, intParam(req, "id", -1));
        reply(res);
    });

    svr.Get("/setSwitch", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        PinState v;
        if (parseState(req.get_param_value("value"), v))
            setSwitch(c, intParam(req, "id", -1), v);
        reply(res);
    });

    // Moving a gate only changes its x and y; the logic is untouched.
    svr.Get("/moveGate", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(m);
        auto it = c.gates.find(intParam(req, "id", -1));
        if (it != c.gates.end()) {
            it->second.pos.first = intParam(req, "x", it->second.pos.first);
            it->second.pos.second = intParam(req, "y", it->second.pos.second);
        }
        reply(res);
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