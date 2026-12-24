#!/bin/sh
# Prevod vsega. Potrebuje g++ in zig (pip install ziglang) za Windows in brskalnik.
set -e; mkdir -p build; Z="${ZIG:-python3 -m ziglang}"
$Z c++ -target wasm32-wasi -mexec-model=reactor -O3 -ffast-math -fno-exceptions -s wasm.cpp -o build/motor.wasm & A=$!
$Z c++ -std=c++17 -target x86_64-windows-gnu -O2 -ffast-math -s main.cpp -o build/SimulatorMotorjev.exe -lwinmm & B=$!
g++ -std=c++17 -O2 -ffast-math -Wall main.cpp -o build/simulator-linux -ldl -lpthread
wait $A; wait $B; python3 build_page.py
