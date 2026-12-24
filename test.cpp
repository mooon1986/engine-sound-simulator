// Meritve: test <motor|-1> [mapa]  zapiše WAV in izpiše vrtljaje, navor, moč, glasnost.
#include "engine.hpp"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
using namespace motor;
static Engine E;
int main(int c, char **a) {
  int only = c > 1 ? atoi(a[1]) : -1; const float sr = 48000;
  for (int n = 0; n < NENG; n++) {
    if (only >= 0 && n != only) continue;
    E.init(sr); E.ctl(AUTODRIVE, 0); E.select(n); std::vector<float> o; float b[512]; double peakKW = 0, peakNm = 0, tk = 0; float idle = 0, imin = 1e9, imax = 0, rmax = 0, vmax = 0; int bad = 0; double t0 = clock(), started = -1; int gmax = 0; float map_i = 0;
    double sIdle = 0, sFull = 0; int nI = 0, nF = 0;
    E.ctl(IGNITION, 1);
    auto run = [&](double T, int ph) { for (int i = 0; i < T * sr / 256; i++) { E.render(b, 256); tk += 256 / sr; double e2 = 0; for (float x : b) { if (!(std::fabs(x) <= 1)) bad++; o.push_back(x); e2 += x * x; }
      float *s = E.state; if (s[6] == 2 && started < 0) started = tk; if (ph == 1) { idle = s[0]; if (s[0] < imin) imin = s[0]; if (s[0] > imax) imax = s[0]; map_i = s[4]; sIdle += e2; nI += 512; }
      if (ph == 2) { sFull += e2; nF += 512; if (s[2] > peakKW) peakKW = s[2], rmax = s[0]; if (s[3] > peakNm) peakNm = s[3]; if (s[1] > vmax) vmax = s[1]; if (s[5] > gmax) gmax = s[5]; } } };
    run(4, 0); run(3, 1); E.ctl(AUTODRIVE, 1); run(28, 2);
    double cpu = (clock() - t0) / CLOCKS_PER_SEC / tk;
    printf("%2d %-26s start %.1fs idle %4.0f (%.0f-%.0f) map %.2f | %4.0f kW @%5.0f %5.0f Nm  %3.0f km/h g%d | rms idle %.1f full %.1f dB bad %d cpu %.0f%%\n", n + 1, SPECS[n].name, started, idle, imin, imax, map_i, peakKW, rmax, peakNm, vmax, gmax, 10 * log10(sIdle / nI + 1e-12), 10 * log10(sFull / nF + 1e-12), bad, cpu * 100);
    if (c > 2) { std::string f = std::string(a[2]) + "/" + std::to_string(n + 1) + ".f32"; FILE *q = fopen(f.c_str(), "wb"); fwrite(o.data(), 4, o.size(), q); fclose(q); }
  }
}
