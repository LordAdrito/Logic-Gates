#include "format.h"

static std::string typeName(GateType t) {
    switch (t) {
        case GateType::AND:    return "AND";
        case GateType::OR:     return "OR";
        case GateType::NOT:    return "NOT";
        case GateType::NAND:   return "NAND";
        case GateType::NOR:    return "NOR";
        case GateType::XOR:    return "XOR";
        case GateType::XNOR:   return "XNOR";
        case GateType::SWITCH: return "SWITCH";
    }
    return "UNKNOWN";
}

static std::string stateName(PinState s) {
    if (s == PinState::LOW)  return "LOW";
    if (s == PinState::HIGH) return "HIGH";
    return "UNDEFINED";
}

std::string snippet(const Circuit& c) {
    std::string out = "{\"gates\":[";
    bool first = true;
    for (const auto& [id, g] : c.gates) {
        if (!first) out += ",";
        first = false;
        out += "{\"id\":" + std::to_string(g.id)
             + ",\"type\":\"" + typeName(g.type) + "\""
             + ",\"x\":" + std::to_string(g.pos.first)
             + ",\"y\":" + std::to_string(g.pos.second)
             + ",\"pins\":" + std::to_string(g.input.size())
             + ",\"output\":\"" + stateName(g.output) + "\"}";
    }
    out += "],\"wires\":[";
    first = true;
    for (const auto& [id, w] : c.wires) {
        if (!first) out += ",";
        first = false;
        out += "{\"id\":" + std::to_string(w.id)
             + ",\"from\":" + std::to_string(w.fromGate)
             + ",\"to\":" + std::to_string(w.toGate)
             + ",\"pin\":" + std::to_string(w.toPin) + "}";
    }
    out += "]}";
    return out;
}