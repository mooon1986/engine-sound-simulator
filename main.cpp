// Terminalski program: Windows (WinMM) in Linux (ALSA, naložen sproti).
#include "engine.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#else
#include <dlfcn.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif
using namespace motor;

static constexpr int SR = 48000, FR = 480;
static bool en = true;  // jezik: slovenski sistem dobi slovenščino, drugi angleščino
static Engine eng; static std::mutex mx; static std::atomic<bool> quit{false};
static FILE *rec = nullptr; static uint32_t recBytes = 0; static int recNo = 0; static std::string recName;

static void wavHead(FILE *f, uint32_t n) {
  auto u32 = [&](uint32_t x) { fwrite(&x, 4, 1, f); }; auto u16 = [&](uint16_t x) { fwrite(&x, 2, 1, f); };
  fseek(f, 0, SEEK_SET); fwrite("RIFF", 1, 4, f); u32(36 + n); fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(SR); u32(SR * 4); u16(4); u16(16); fwrite("data", 1, 4, f); u32(n);
}
static void toggleRec() {
  if (rec) { wavHead(rec, recBytes); fclose(rec); rec = nullptr; return; }
  for (;;) { recName = std::string(en ? "engine_recording_" : "motor_posnetek_") + std::to_string(++recNo) + ".wav"; FILE *t = fopen(recName.c_str(), "rb"); if (!t) break; fclose(t); }
  rec = fopen(recName.c_str(), "wb"); recBytes = 0; if (rec) wavHead(rec, 0);
}
static void fill(int16_t *o) {
  float b[FR * 2]; std::lock_guard<std::mutex> g(mx); eng.render(b, FR);
  for (int i = 0; i < FR * 2; i++) o[i] = (int16_t)(b[i] * 32000);
  if (rec) { fwrite(o, 4, FR, rec); recBytes += FR * 4; }
}

#ifdef _WIN32
static bool audioOk = true;
static void audio() {
  constexpr int NB = 5; WAVEFORMATEX f = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0}; HWAVEOUT h; HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
  if (waveOutOpen(&h, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
    audioOk = false; int16_t t[FR * 2]; while (!quit) { fill(t); Sleep(10); } return;
  }
  static int16_t d[NB][FR * 2]; WAVEHDR w[NB] = {};
  for (int i = 0; i < NB; i++) { w[i].lpData = (LPSTR)d[i]; w[i].dwBufferLength = FR * 4; waveOutPrepareHeader(h, &w[i], sizeof(WAVEHDR)); w[i].dwFlags |= WHDR_DONE; }
  while (!quit) {
    bool any = false;
    for (auto &x : w) if (x.dwFlags & WHDR_DONE) { x.dwFlags &= ~WHDR_DONE; fill((int16_t *)x.lpData); waveOutWrite(h, &x, sizeof(WAVEHDR)); any = true; }
    if (!any) WaitForSingleObject(ev, 50);
  }
  waveOutReset(h); waveOutClose(h);
}
#else
static bool audioOk = true;
static void audio() {
  void *l = dlopen("libasound.so.2", RTLD_NOW), *pcm = nullptr;
  auto open_ = l ? (int (*)(void **, const char *, int, int))dlsym(l, "snd_pcm_open") : nullptr;
  auto par = l ? (int (*)(void *, int, int, unsigned, unsigned, int, unsigned))dlsym(l, "snd_pcm_set_params") : nullptr;
  auto wr = l ? (long (*)(void *, const void *, unsigned long))dlsym(l, "snd_pcm_writei") : nullptr;
  auto rc = l ? (int (*)(void *, int, int))dlsym(l, "snd_pcm_recover") : nullptr;
  int16_t d[FR * 2];
  if (!open_ || !par || !wr || !rc || open_(&pcm, "default", 0, 0) < 0 || par(pcm, 2, 3, 2, SR, 1, 50000) < 0) {
    audioOk = false; while (!quit) { fill(d); std::this_thread::sleep_for(std::chrono::milliseconds(10)); } return;
  }
  while (!quit) { fill(d); long n = wr(pcm, d, FR); if (n < 0) rc(pcm, (int)n, 1); }
}
#endif

static float gas = 0, brak = 0, clu = 0, vol = .8f; static bool abox = true, tc = true, ad = false; static int mic = 0;
static const char *T(const char *sl, const char *eng_) { return en ? eng_ : sl; }
static const char *MICS[2][4] = {{"zunaj", "kabina", "pod pokrovom", "ob izpuhu"}, {"outside", "cabin", "engine bay", "exhaust"}};
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static std::string pad(const char *s, int w) { int n = 0; for (const char *p = s; *p; p++) if ((*p & 0xC0) != 0x80) n++; std::string r = s; while (n++ < w) r += ' '; return r; }
static std::string bar(float x, int w, const char *col) {
  int n = (int)(clampf(x, 0, 1) * w + .5f); std::string s = std::string("\x1b[") + col + "m"; for (int i = 0; i < w; i++) { if (i == n) s += "\x1b[90m"; s += i < n ? "█" : "░"; } return s + "\x1b[0m";
}
static void draw() {
  float s[NSTATE]; int idx; { std::lock_guard<std::mutex> g(mx); memcpy(s, eng.state, sizeof s); idx = eng.index(); }
  const Spec &e = SPECS[idx]; std::string o = "\x1b[H"; char b[256];
  auto line = [&](const std::string &x) { o += "  " + x + "\x1b[K\r\n"; };
  line(T("\x1b[1mVRSTNI RED VŽIGA\x1b[0m   zvok nastaja sproti, brez posnetkov", "\x1b[1mENGINE SOUND SIMULATOR\x1b[0m   simulated live, no samples")); line("");
  for (int i = 0; i < 9; i++) {
    std::string r; for (int k = 0; k < 2; k++) { int n = i + 9 * k; snprintf(b, sizeof b, "%s %2d  ", n == idx ? "\x1b[97;44m" : "", n + 1); r += b + pad(T(SPECS[n].name, ENGLISH[n][0]), 28) + "\x1b[0m   "; } line(r);
  }
  line(""); line(std::string("\x1b[36m") + T(e.desc, ENGLISH[idx][1]) + "\x1b[0m"); line("");
  snprintf(b, sizeof b, "\x1b[1m%6.0f\x1b[0m %s  ", s[0], T("vrt/min", "rpm")); line(b + bar(s[0] / e.red, 48, s[0] > e.red * .93f ? "91" : "92"));
  line(T("plin ", "gas ") + bar(s[7], 20, "92") + T("  zavora ", "  brake ") + bar(s[8], 10, "91") + T("  sklopka ", "  clutch ") + bar(s[9], 8, "93"));
  if (e.prop) snprintf(b, sizeof b, T("propeler, %d kraki      %6.0f kW   %6.0f Nm   sesanje %.2f bar", "propeller, %d blades   %6.0f kW   %6.0f Nm   manifold %.2f bar"), (int)e.prop, s[2], s[3], s[4]);
  else { char g[4] = "N"; if (s[5] > 0) snprintf(g, sizeof g, "%d", (int)s[5]); snprintf(b, sizeof b, T("prestava \x1b[1m%s\x1b[0m  %4.0f km/h  %6.0f kW   %6.0f Nm   sesanje %.2f bar", "gear \x1b[1m%s\x1b[0m  %4.0f km/h  %6.0f kW   %6.0f Nm   manifold %.2f bar"), g, s[1], s[2], s[3], s[4]); }
  line(b);
  snprintf(b, sizeof b, T("menjalnik %s   zdrs %s   mikrofon %s   glasnost %d%%", "gearbox %s   traction control %s   mic %s   volume %d%%"), abox ? T("samodejni", "automatic") : T("ročni", "manual"), tc ? T("nadzorovan", "on") : T("prost", "off"), MICS[en][mic], (int)(vol * 100 + .5f)); line(b);
  std::string st = s[6] == 2 ? T("\x1b[92mmotor teče\x1b[0m", "\x1b[92mengine running\x1b[0m") : s[6] == 1 ? T("\x1b[93mzaganjam ...\x1b[0m", "\x1b[93mstarting ...\x1b[0m") : T("\x1b[90mmotor je ugasnjen, pritisni E\x1b[0m", "\x1b[90mengine off, press E\x1b[0m"); if (ad) st += T("   \x1b[96mvozi sam\x1b[0m", "   \x1b[96mauto-drive\x1b[0m"); if (rec) st += T("   \x1b[91m● snemam ", "   \x1b[91m● recording ") + recName + "\x1b[0m"; if (!audioOk) st += T("   \x1b[91mni zvočne naprave\x1b[0m", "   \x1b[91mno audio device\x1b[0m"); line(st);
  line("");
  if (en) {
    line("\x1b[1mE\x1b[0m ignition   \x1b[1mW/↑\x1b[0m throttle   \x1b[1mS/↓\x1b[0m brake   \x1b[1mV\x1b[0m clutch   \x1b[1mSpace\x1b[0m blip   \x1b[1m0-9\x1b[0m hold throttle");
    line("\x1b[1mX/Z\x1b[0m gear up/down   \x1b[1mG\x1b[0m gearbox   \x1b[1mT\x1b[0m traction control   \x1b[1mA\x1b[0m auto-drive   \x1b[1mL\x1b[0m slovensko");
    line("\x1b[1m← →\x1b[0m engine   \x1b[1mC\x1b[0m mic   \x1b[1mR\x1b[0m record WAV   \x1b[1m+/-\x1b[0m volume   \x1b[1mQ\x1b[0m quit");
  } else {
    line("\x1b[1mE\x1b[0m vžig   \x1b[1mW/↑\x1b[0m plin   \x1b[1mS/↓\x1b[0m zavora   \x1b[1mV\x1b[0m sklopka   \x1b[1mpreslednica\x1b[0m pohodi plin   \x1b[1m0-9\x1b[0m drži plin");
    line("\x1b[1mX/Z\x1b[0m prestava gor/dol   \x1b[1mG\x1b[0m menjalnik   \x1b[1mT\x1b[0m nadzor zdrsa   \x1b[1mA\x1b[0m vozi sam   \x1b[1mL\x1b[0m English");
    line("\x1b[1m← →\x1b[0m motor   \x1b[1mC\x1b[0m mikrofon   \x1b[1mR\x1b[0m snemaj v WAV   \x1b[1m+/-\x1b[0m glasnost   \x1b[1mQ\x1b[0m izhod");
  }
  o += "\x1b[J";
  fwrite(o.data(), 1, o.size(), stdout); fflush(stdout);
}

static void C(int id, float v) { std::lock_guard<std::mutex> g(mx); eng.ctl(id, v); }
static void key(int k) {  // enkratni pritiski
  if (k >= 'A' && k <= 'Z') k += 32;
  if (k >= '0' && k <= '9') { C(HOLD, k == '0' ? 0 : (k - '0') / 9.f); return; }
  switch (k) {
    case 'q': quit = true; break; case 'l': en = !en; break; case ' ': C(BLIP, 1); break;
    case 'e': { bool on = eng.state[6] > 0; if (on && ad) { ad = false; C(AUTODRIVE, 0); } C(IGNITION, on ? 0 : 1); break; }
    case 'x': C(GEAR_UP, 1); break; case 'z': C(GEAR_DOWN, 1); break;
    case 'g': abox = !abox; C(AUTOBOX, abox); break; case 't': tc = !tc; C(TRACTION, tc); break;
    case 'a': ad = !ad; C(AUTODRIVE, ad); break; case 'c': mic = (mic + 1) & 3; C(MIC, (float)mic); break;
    case 'r': { std::lock_guard<std::mutex> g(mx); toggleRec(); break; }
    case '+': case '=': vol = clampf(vol + .05f, 0, 1); C(VOLUME, vol); break; case '-': vol = clampf(vol - .05f, 0, 1); C(VOLUME, vol); break;
    case 1000: case 1001: { std::lock_guard<std::mutex> g(mx); bool on = eng.state[6] > 0; eng.select(eng.index() + (k == 1001 ? 1 : NENG - 1)); if (on) eng.ctl(IGNITION, 1); break; }
  }
}
static void pedals(float a, float b, float c) {
  if (a != gas) C(GAS, gas = a);
  if (b != brak) C(BRAKE, brak = b);
  if (c != clu) C(CLUTCH, clu = c);
}

int main(int argc, char **argv) {
#ifdef _WIN32
  en = PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_SLOVENIAN;
#else
  const char *lc = getenv("LC_ALL"); if (!lc || !*lc) lc = getenv("LC_MESSAGES"); if (!lc || !*lc) lc = getenv("LANG");
  en = !lc || strncmp(lc, "sl", 2) != 0;
#endif
  for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--en")) en = true; else if (!strcmp(argv[i], "--sl")) en = false; }
  eng.init(SR);
#ifdef _WIN32
  SetConsoleOutputCP(65001); SetConsoleTitleW(en ? L"Engine sound simulator" : L"Simulator zvoka motorjev");
  HANDLE in = GetStdHandle(STD_INPUT_HANDLE), out = GetStdHandle(STD_OUTPUT_HANDLE); DWORD m0 = 0, m1 = 0;
  GetConsoleMode(out, &m1); SetConsoleMode(out, m1 | ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT);
  GetConsoleMode(in, &m0); SetConsoleMode(in, ENABLE_EXTENDED_FLAGS | ENABLE_PROCESSED_INPUT);
#else
  termios t0; tcgetattr(0, &t0); termios t1 = t0; t1.c_lflag &= ~(ICANON | ECHO); t1.c_cc[VMIN] = 0; t1.c_cc[VTIME] = 0; tcsetattr(0, TCSANOW, &t1);
#endif
  printf("\x1b[?1049h\x1b[?25l"); std::thread th(audio);
#ifdef _WIN32
  bool dn[256] = {};
  while (!quit) {
    DWORD n = 0; GetNumberOfConsoleInputEvents(in, &n); INPUT_RECORD r[32];
    if (n && ReadConsoleInputW(in, r, 32, &n)) for (DWORD i = 0; i < n; i++) {
      if (r[i].EventType == FOCUS_EVENT) { memset(dn, 0, sizeof dn); continue; }
      if (r[i].EventType != KEY_EVENT) continue;
      auto &k = r[i].Event.KeyEvent; int c = k.wVirtualKeyCode & 255; bool was = dn[c]; dn[c] = k.bKeyDown; if (!k.bKeyDown || was) continue;
      if (c == VK_LEFT) key(1000); else if (c == VK_RIGHT) key(1001); else if (c != 'W' && c != 'S' && c != 'V' && k.uChar.UnicodeChar) key(k.uChar.UnicodeChar);
    }
    pedals(dn['W'] || dn[VK_UP], dn['S'] || dn[VK_DOWN], dn['V']); draw(); Sleep(33);
  }
  th.join(); SetConsoleMode(in, m0); SetConsoleMode(out, m1);
#else
  // Terminal ne sporoči, kdaj tipko spustiš, zato pedal popusti kmalu po zadnji ponovitvi.
  double tg = 0, tb = 0, tcl = 0;
  while (!quit) {
    char b[64]; int n = (int)read(0, b, sizeof b); double t = now();
    for (int i = 0; i < n; i++) {
      int c = b[i]; if (c == 27 && i + 2 < n && b[i + 1] == '[') { c = b[i + 2]; i += 2; if (c == 'A') tg = t; else if (c == 'B') tb = t; else if (c == 'C') key(1001); else if (c == 'D') key(1000); continue; }
      if (c == 'w' || c == 'W') tg = t; else if (c == 's' || c == 'S') tb = t; else if (c == 'v' || c == 'V') tcl = t; else key(c);
    }
    pedals(t - tg < .55, t - tb < .55, t - tcl < .55); draw(); pollfd p{0, POLLIN, 0}; poll(&p, 1, 33);
  }
  th.join(); tcsetattr(0, TCSANOW, &t0);
#endif
  if (rec) toggleRec();
  printf("\x1b[?25h\x1b[?1049l"); return 0;
}
