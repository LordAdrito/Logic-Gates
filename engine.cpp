#include <vector>
#include "engine.h"
#include <queue>
#include <print>

static PinState invert(PinState s){
    switch(s){
        case PinState::LOW:
            return PinState::HIGH;
        case PinState::HIGH:
            return PinState::LOW;
        case PinState::UNDEFINED:
            return PinState::UNDEFINED;
    }
    return PinState::UNDEFINED;
}

int values (PinState p){
    if (p == PinState::LOW) return 0;
    else if (p == PinState::HIGH) return 1;
    else return -1;
}

PinState evaluateGate(GateType type, const std::vector<PinState>& inputs){
    bool anylow = false;
    bool anyhigh = false;
    bool anyundef = false;
    bool highflip = false;
    for (const auto& p : inputs){
        if (p == PinState::LOW) anylow = true;
        if (p == PinState::HIGH) {anyhigh = true; highflip=!highflip;}
        if (p == PinState::UNDEFINED) anyundef = true;
    }
    PinState andresult = anylow? PinState::LOW : (anyundef? PinState::UNDEFINED : PinState::HIGH);
    PinState orresult = anyhigh? PinState::HIGH : (anyundef? PinState::UNDEFINED : PinState::LOW);
    PinState xorresult = anyundef? PinState::UNDEFINED : (highflip? PinState::HIGH : PinState::LOW);
    switch(type){
        case GateType::SWITCH:
            break;
        case GateType::AND:
            return andresult;
        case GateType::OR:
            return orresult;
        case GateType::XOR:
            return xorresult;
        case GateType::NOT:
            if (inputs.empty()) return PinState::UNDEFINED;
            return invert(inputs[0]);
        case GateType::NAND:
            return invert(andresult);
        case GateType::NOR:
            return invert(orresult);
        case GateType::XNOR:    
            return invert(xorresult);
        default:
            break;
    }
    return PinState::UNDEFINED;
}

std::vector<PinState> readInputs(const Circuit& c, const Gate& g){
    std::vector<PinState> inputs;
    for (const auto& wireId : g.input){
        if (wireId == -1) {
            inputs.push_back(PinState::UNDEFINED);
            continue;
        }
        const Wire& w   = c.wires.at(wireId);   // hop 1: wire ID -> the wire
        const Gate& src = c.gates.at(w.fromGate); // hop 2: source gate ID -> the gate
        inputs.push_back(src.output);   
    }
    return inputs;
};

bool propagate(Circuit& c, const std::vector<int>& startGates){
    std::queue<int> q;
    for (int gateId : startGates){
        q.push(gateId);
    }
    int steps = 0;
    int cap = 100*c.gates.size();
    while (!q.empty()){
        if (steps++ > cap) return false;
        int id =q.front();
        q.pop();
        Gate& g = c.gates.at(id);
        if (g.type == GateType::SWITCH) continue;
        std::vector<PinState> inputs = readInputs(c,g);
        PinState newOutput = evaluateGate(g.type, inputs);
        std::vector<int> inputsforprint;
        for(auto i : inputs) inputsforprint.push_back(values(i));
        std::println("Gate {} for input{} results in {}.", g.id, inputsforprint, values(newOutput));
        if (newOutput!= g.output){
            g.output = newOutput;
            for (const auto& [wireId,w] : c.wires){
                if (w.fromGate == id) q.push(w.toGate);
                
            }
        }
    }
    return true;
}

bool setSwitch(Circuit& c, int gateId, PinState value){
    if (c.gates.find(gateId) == c.gates.end() || c.gates[gateId].type != GateType::SWITCH)
    return false;
    
    c.gates[gateId].output = value;
    std::vector<int> outgate;
    for (const auto& [k, w] : c.wires){
        if(w.fromGate== gateId) outgate.push_back(w.toGate);
    }
    return propagate(c, outgate);
}


