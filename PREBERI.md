# Simulator zvoka motorjev

- `engine.hpp`: celotna fizika in zvok (18 motorjev je v tabeli na vrhu)
- `main.cpp`: program za terminal (Windows, Linux)
- `wasm.cpp`, `page.html`: ista koda za brskalnik
- `test.cpp`: meritve vrtljajev, moči in glasnosti
- `build.sh`: prevod vsega v mapo `build`

Samo program za Linux: `g++ -std=c++17 -O2 -ffast-math main.cpp -o simulator -ldl -lpthread`

Posnetki (tipka R) se shranijo kot WAV v mapo, iz katere je program zagnan.
