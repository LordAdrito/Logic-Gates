#include "commands.h"

int addGate(Circuit& c, GateType type, int x, int y, int pins) {
    
    if (type == GateType::SWITCH) pins = 0;
    else if (type == GateType::NOT) pins = 1;
    else if (pins < 2) pins = 2;

    Gate g;
    g.id = c.nextGateId;
    c.nextGateId++;
    g.type = type;
    g.input.assign(pins, -1);   
    g.pos.first = x;
    g.pos.second = y;
    c.gates[g.id] = g; 
    return g.id;
}

int connect(Circuit& c, int fromGate, int toGate, int pin){
    Wire w;
    w.id = c.nextWireId++;
    w.fromGate = fromGate;
    w.toGate = toGate;
    w.toPin = pin;
    c.wires[w.id] = w;
    if (c.gates.find(toGate) == c.gates.end()) return -1;
    else if (pin<0 || pin>=c.gates[toGate].input.size()) return -1;
    c.gates[toGate].input[pin] = w.id; 
    propagate(c, {toGate});
    return w.id;
}

bool disconnect(Circuit& c, int wireId){
    if (c.wires.find(wireId) == c.wires.end()) return false;
    int h= c.wires[wireId].toGate; 
    int k= c.wires[wireId].toPin;
    c.gates[h].input[k]=-1;
    c.wires.erase(wireId);
    propagate(c, {h});
    return true;
}

bool deleteGate(Circuit& c, int gateId){
    if (c.gates.find(gateId) == c.gates.end()) return false;
    std::vector<int> IDs;
    for (const auto &[k,v] : c.wires){
       if( v.fromGate == gateId || v.toGate == gateId) IDs.push_back(k);
    }
    for (int i: IDs)
    disconnect(c, i);
    c.gates.erase(gateId);
    return true;
}
