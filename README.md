# Bitfoundry
 
**A logic circuit simulator that runs in your browser, with the actual logic written in C++.**
 
Drag gates onto a canvas, wire them together, flip switches, and watch signals flow through your circuit in real time. Every click is evaluated by a C++ engine on the server, not faked in JavaScript.
 
**[▶ Try it live](https://bitfoundry-uovg.onrender.com)** (works on phones too)
 
> Hosted on a free tier, so if nobody has visited in a while the first load can take a few seconds to wake up.
 
---
 
## Features
 
- **Gates:** AND, OR, NOT, NAND, NOR, XOR, XNOR (up to 6 inputs each), plus toggleable **switches** as inputs
- **Live signals:** wires and pins are color-coded: orange = HIGH, blue = LOW, grey = undefined
- **Feedback loops work:** build latches and memory cells, not just feed-forward circuits
- **Three-valued logic:** an unconnected input is *undefined*, not silently 0, and the engine follows the real dominance rules (an AND with one LOW input is LOW even if another input is floating)
- **Touch-friendly:** drag, wire, select, delete and clear all work on a phone, with a thumb-reach action bar
- **Your own workspace:** every visitor gets a private circuit, so nobody edits anyone else's work
 
## Try it: build an SR latch
 
A classic first memory circuit, made from two NOR gates:
 
1. Place two **Switches** (call them **S** and **R**) and two **NOR** gates (**A** and **B**).
2. Wire **R → top input of A**, and **S → top input of B**.
3. Cross-couple the gates: **A's output → bottom input of B**, and **B's output → bottom input of A**.
4. Tap **S** to set it. A goes HIGH. Tap **S** again to turn it off, and A *stays* HIGH: the circuit remembers.
5. Tap **R** to reset it, and A drops to LOW and holds that instead.
 
Until you set or reset it once, the outputs stay grey (undefined), just like a real latch at power-up.
 
## How it works
 
```
 Browser (canvas UI)  ──HTTP──▶  C++ server  ──▶  Engine
   draws the circuit            thin routes        evaluates gates,
   sends your actions           per-visitor        propagates signals
   ◀── JSON snapshot ───────    circuits           
```
 
- The **frontend** is a single `index.html`: no frameworks, no build step, drawn on an HTML5 canvas.
- Each action (place a gate, draw a wire, flip a switch...) is a small request to the **server**, which applies it to that visitor's circuit and replies with a full JSON snapshot. The UI just redraws what it's told.
- The **engine** is event-driven: when something changes, affected gates go into a queue and are re-evaluated until the circuit settles. A step cap catches circuits that never settle (oscillators) instead of hanging.
- The server uses [cpp-httplib](https://github.com/yhirose/cpp-httplib) (vendored, header-only), so there are no dependencies to install.
 
## Run it locally
 
**With Docker** (simplest, no compiler needed):
 
```bash
docker build -t bitfoundry .
docker run --rm -p 8080:8080 -e PORT=8080 bitfoundry
```
 
**From source.** You need a C++23 compiler with `<print>` and range formatting (GCC 15 or newer):
 
```bash
g++ -std=c++23 -O2 server.cpp engine.cpp commands.cpp format.cpp -o server
./server
```
 
Then open **http://localhost:8080**.
 
> By default the server listens on `127.0.0.1:8080`. If a `PORT` environment variable is set (as cloud hosts do), it listens on that port on all interfaces instead.
 
### Tests
 
`test.cpp` exercises the engine directly, with no server. It builds an SR latch out of two NOR gates and checks that it sets, holds, resets and holds again:
 
```bash
g++ -std=c++23 test.cpp engine.cpp format.cpp -o test
./test
```
 
## Project structure
 
```
├── server.cpp      HTTP routes, per-visitor circuits (the thin layer)
├── engine.cpp/.h   Gate evaluation and signal propagation
├── commands.cpp/.h Add / connect / disconnect / delete operations
├── format.cpp/.h   Turns a circuit into the JSON snapshot the UI draws
├── type.h          Core types: Gate, Wire, Circuit, GateType, PinState
├── test.cpp        SR-latch test for the engine
├── httplib.h       cpp-httplib (vendored)
├── Dockerfile      Container build, also used for deployment
└── web/
    └── index.html  The whole UI
```
 
## API
 
Every route is a `GET` and returns the full circuit as JSON.
 
| Route | Purpose |
|---|---|
| `/state` | Current circuit |
| `/addGate?type=&x=&y=&pins=` | Add a gate (`type`: `AND` `OR` `NOT` `NAND` `NOR` `XOR` `XNOR` `SWITCH`) |
| `/connect?from=&to=&pin=` | Wire one gate's output to an input pin on another |
| `/disconnect?wire=` | Remove a wire |
| `/deleteGate?id=` | Remove a gate (and its wires) |
| `/setSwitch?id=&value=` | Set a switch to `HIGH` or `LOW` |
| `/moveGate?id=&x=&y=` | Reposition a gate |
| `/clear` | Remove everything |
 
## Notes
 
- Circuits live in server memory, so they reset when the server restarts.
- Planned: traditional gate symbols (the D-shaped AND, curved OR, triangle NOT) in place of labeled boxes.
 
---
 
Built by [Lord Adrito](https://github.com/LordAdrito).
