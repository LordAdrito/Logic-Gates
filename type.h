#pragma once
#include <vector>
#include <unordered_map>

enum class PinState{
    LOW,
    HIGH,
    UNDEFINED
};

enum class GateType{
    AND,
    OR,
    NOT,
    NAND,
    NOR,
    XOR,
    XNOR,
    SWITCH
};

struct Wire{
    int id;
    int fromGate;
    int toGate;
    int toPin;
};

struct Gate{
    GateType type;
    int id;
    std::vector <int> input;
    PinState output = PinState::UNDEFINED;
    std::pair <int, int> pos;
};

struct Circuit{
    std::unordered_map<int, Gate> gates;   // gate ID -> gate
    std::unordered_map<int, Wire> wires;   // wire ID -> wire
    int nextGateId = 1;                    // next free ID, for gates and wires
    int nextWireId = 1;
};











