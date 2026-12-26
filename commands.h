#pragma once
#include "engine.h"

int addGate(Circuit& c, GateType type, int x, int y, int pins = 2); // returns the new ID.
int connect(Circuit& c, int fromGate, int toGate, int pin);
bool disconnect(Circuit& c, int wireId);
bool deleteGate(Circuit& c, int gateId);