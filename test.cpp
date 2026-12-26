#include "engine.h"
#include "format.h"
#include <print>


void addGate(Circuit& c, int id, GateType type, int pins) {
    Gate g;
    g.id = id;
    g.type = type;
    g.input.assign(pins, -1);   
    c.gates[id] = g;
}

void addWire(Circuit& c, int id, int from, int to, int pin) {
    Wire w;
    w.id = id;
    w.fromGate = from;
    w.toGate = to;
    w.toPin = pin;
    c.wires[id] = w;
    c.gates[to].input[pin] = id;   
}

int main(){
    std::println("start");
    Circuit c;

    addGate(c, 1, GateType::SWITCH, 0);   // S
    addGate(c, 2, GateType::SWITCH, 0);   // R
    addGate(c, 3, GateType::NOR, 2);      // Q
    addGate(c, 4, GateType::NOR, 2);      // Qbar

    addWire(c, 1, 2, 3, 0);   // R    -> Q pin 0
    addWire(c, 2, 1, 4, 0);   // S    -> Qbar pin 0
    addWire(c, 3, 3, 4, 1);   // Q    -> Qbar pin 1
    addWire(c, 4, 4, 3, 1);   // Qbar -> Q pin 1

    auto report = [&](const char* label) {
        std::println(">>> {}: Q={} Qbar={}\n", label, values(c.gates.at(3).output), values(c.gates.at(4).output));
    };

    setSwitch(c, 1, PinState::LOW);  setSwitch(c, 2, PinState::LOW);
    report("S=LOW R=LOW (no state yet)");

    setSwitch(c, 1, PinState::HIGH);
    report("S=HIGH (set)");

    setSwitch(c, 1, PinState::LOW);
    report("S=LOW again (should HOLD)");

    setSwitch(c, 2, PinState::HIGH);
    report("R=HIGH (reset)");

    setSwitch(c, 2, PinState::LOW);
    report("R=LOW again (should HOLD)");
    std::println("{}", snippet(c));

    return 0;
}

