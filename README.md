# Engine sound simulator

**Try it in the browser: https://claude.ai/artifact/DZMrTNrqzAAeCASuRAT76v**

Real-time engine sounds in C++. No samples: the sound comes from simulated cylinder pressure, valve flow and pressure waves travelling through the exhaust. 18 engines, from a muscle V8 to a V12 fighter plane.

The same core (`engine.hpp`) runs in a terminal and, compiled to WebAssembly, in the browser. The interface is in English and Slovenian; code comments are in Slovenian. Slovenian readme: [PREBERI.md](PREBERI.md).

Inspired by the Reddit post "I asked Claude Opus 5.6 for realistic engine sounds in pure C++". Written with Claude.

## Build

Linux terminal program:

    g++ -std=c++17 -O2 -ffast-math main.cpp -o simulator -ldl -lpthread

Everything (Linux, Windows, browser page) into `build/`, using Zig as the cross compiler:

    pip install ziglang
    sh build.sh

The Windows build compiles but has not been tested on a real Windows machine yet.

The terminal program follows the system language. Force one with `--en` or `--sl`.

## Keys

| Key | Action |
| --- | --- |
| E | ignition |
| W / S / V | throttle, brake, clutch |
| Space | blip the throttle |
| 0-9 | hold throttle |
| X / Z | gear up, down |
| G / T | automatic gearbox, traction control |
| A | auto-drive |
| Left / Right | change engine |
| C | microphone position |
| R | record WAV (terminal program) |
| + / - | volume (terminal program) |
| L | switch language |
| Q | quit (terminal program) |

## How it works

- Each cylinder tracks gas pressure, mass and temperature through compression, combustion and valve flow. Torque follows from the pressure.
- Exhaust pipes are digital waveguides with junctions, a muffler and an open end. Strong waves travel faster, which adds the rasp at full throttle.
- Combustion varies from cycle to cycle, so idle is not perfectly regular.

Engines are rows in the `SPECS` table at the top of `engine.hpp`.

## License

MIT
