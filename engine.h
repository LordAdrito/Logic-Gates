#pragma once
#include <vector>
#include "type.h"

// Pure: compute one gate's output from its input values. Touches nothing else.
PinState evaluateGate(GateType type, const std::vector<PinState>& inputs);

int values (PinState p); //converter from pinstate to printable values

// Look at a gate's input pins and return the value each one currently sees.
std::vector<PinState> readInputs(const Circuit& c, const Gate& g);

// The queue loop. Re-evaluates the given gates and spreads changes onward.
// Returns false if it hit the step cap (the circuit is oscillating).
bool propagate(Circuit& c, const std::vector<int>& startGates);

// User flips a switch: store the value, then kick off propagation.
bool setSwitch(Circuit& c, int gateId, PinState value);