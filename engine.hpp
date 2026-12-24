// Simulator zvoka motorjev: jedro.
// Ves zvok nastane sproti iz fizike: tlak v valjih, pretok skozi ventile,
// valovi v izpušnih ceveh, sesanje, mehanski hrup. Nobenih posnetkov.
#pragma once
#include <cmath>
#include <cstdint>

namespace motor {

constexpr float PI = 3.14159265f, R = 287.f, GAM = 1.33f, PATM = 101325.f;
constexpr int MAXC = 12, NENG = 18, NSTATE = 16 + MAXC * 4;

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

struct Spec {
  const char *name, *desc;
  int cyl;            // valji (pri wanklu: komore)
  float cycle;        // stopinj ročične gredi na delovni cikel: 720, 360 ali 1080
  float liters, comp, idle, red;
  float fire[MAXC];   // kot vžiga za vsak valj
  int8_t bank[MAXC];  // 0 levo, 1 desno
  int8_t pipe[MAXC];  // cev iz glave, v katero piha valj
  float primL, primD, spread;   // cevi iz glave: dolžina m, premer mm, razlika dolžin
  float collL, collD;           // zbiralnik
  int tails; float cross;       // število izpuhov, povezava med stranema
  float tailL, tailD, muffler;  // zadnja cev in dušenje 0..1
  float cam;          // podaljšanje odprtja ventilov (1 = cestni motor)
  float turbo, blower;          // največji nadtlak v barih
  bool diesel;
  float pops;         // pokanje ob odvzemu plina
  float inertia, mass, wheel, final_;
  int gears; float ratio[8];
  float prop;         // 0 = vozilo, sicer število krakov propelerja
  float intake, mech, gain;
};

#define ONE {0,0,0,0,0,0,0,0,0,0,0,0}
#define OWN {0,1,2,3,4,5,6,7,8,9,10,11}
#define ALT {0,1,0,1,0,1,0,1,0,1,0,1}
static const Spec SPECS[NENG] = {
 {"Ameriški V8","5,7 L, križna gred, neenakomerno bobnenje obeh strani",8,720,5.7f,10,750,6200,
  {0,90,180,270,360,450,540,630},{0,1,1,0,1,0,0,1},OWN,.80f,44,.25f,.6f,70,2,.25f,2.2f,63,.45f,1.f,0,0,false,.5f,.22f,1600,.34f,3.7f,4,{2.8f,1.9f,1.35f,1.f},0,.5f,.6f,1},
 {"V8 s kompresorjem","6,2 L, mehanski polnilnik, značilno cviljenje",8,720,6.2f,9.5f,800,6600,
  {0,90,180,270,360,450,540,630},{0,1,0,1,1,0,1,0},OWN,.75f,47,.2f,.6f,76,2,.3f,2.2f,70,.35f,1.05f,0,.75f,false,.8f,.24f,1850,.35f,3.1f,6,{3.f,2.1f,1.5f,1.15f,.9f,.72f},0,.6f,.6f,1},
 {"V8 z ravno gredjo","4,5 L, enakomerni vžigi, visoki vrtljaji",8,720,4.5f,12.5f,1000,9000,
  {0,90,180,270,360,450,540,630},ALT,OWN,.62f,42,.04f,.45f,62,2,.3f,1.4f,58,.22f,1.15f,0,0,false,.8f,.10f,1480,.34f,4.4f,7,{3.08f,2.19f,1.63f,1.29f,1.03f,.84f,.69f},0,.7f,.5f,1},
 {"Eksotični V10","5,2 L, enakomerni vžigi, dve strani po pet valjev",10,720,5.2f,12.7f,950,8600,
  {0,72,144,216,288,360,432,504,576,648},ALT,OWN,.60f,42,.06f,.5f,66,2,.35f,1.3f,62,.2f,1.12f,0,0,false,.9f,.12f,1500,.34f,4.2f,7,{3.1f,2.2f,1.65f,1.3f,1.05f,.85f,.7f},0,.7f,.5f,1},
 {"Gran turismo V12","6,5 L, gladek in poln, šest valjev na stran",12,720,6.5f,12,900,8500,
  {0,60,120,180,240,300,360,420,480,540,600,660},ALT,OWN,.62f,40,.05f,.55f,68,2,.3f,1.7f,62,.3f,1.1f,0,0,false,.5f,.14f,1650,.35f,4.1f,7,{3.1f,2.2f,1.65f,1.3f,1.05f,.85f,.7f},0,.7f,.5f,1},
 {"Dirkaški V10","3,0 L, formula iz obdobja okoli leta 2000, 18.500 vrt/min",10,720,3.0f,13.5f,4200,18500,
  {0,72,144,216,288,360,432,504,576,648},ALT,OWN,.34f,44,.03f,.28f,66,2,0,.35f,72,0,1.4f,0,0,false,.9f,.022f,640,.33f,5.6f,7,{2.6f,2.05f,1.7f,1.45f,1.26f,1.12f,1.f},0,.8f,.5f,1},
 {"Zračno hlajeni bokser 6","3,6 L, šest ležečih valjev, hrup ventilatorja",6,720,3.6f,11,850,7000,
  {0,120,240,360,480,600},{0,1,0,1,0,1},OWN,.55f,42,.12f,.5f,58,2,.35f,1.0f,56,.3f,1.05f,0,0,false,.6f,.11f,1350,.33f,3.6f,6,{3.5f,2.05f,1.45f,1.13f,.92f,.76f},0,.6f,1.1f,1},
 {"Turbo vrstni 6","3,0 L, turbina, spuščanje tlaka ob odvzemu plina",6,720,3.0f,9.5f,800,7200,
  {0,120,240,360,480,600},{0,0,0,0,0,0},OWN,.35f,42,.15f,.4f,60,1,0,2.8f,82,.25f,1.05f,1.1f,0,false,.9f,.13f,1500,.33f,3.5f,6,{3.8f,2.4f,1.65f,1.25f,1.f,.8f},0,.6f,.5f,1},
 {"Reli petvaljnik","2,1 L turbo, vžig na 144 stopinj, hripav glas",5,720,2.1f,8.5f,950,7800,
  {0,144,288,432,576},{0,0,0,0,0},OWN,.42f,41,.18f,.5f,62,1,0,1.8f,72,.08f,1.15f,1.5f,0,false,1.6f,.09f,1150,.32f,4.6f,6,{3.5f,2.3f,1.7f,1.35f,1.1f,.92f},0,.6f,.5f,1},
 {"Športni kompakt 4","2,0 L, štirje valji, rad se vrti",4,720,2.0f,11.5f,850,8300,
  {0,180,360,540},{0,0,0,0},OWN,.65f,41,.06f,.5f,56,1,0,2.4f,57,.3f,1.12f,0,0,false,.4f,.07f,1200,.31f,4.6f,6,{3.2f,2.1f,1.5f,1.17f,.95f,.78f},0,.9f,.5f,1},
 {"Turbo bokser 4","2,5 L, neenako dolge cevi, utripajoče bobnenje",4,720,2.5f,8.5f,800,6800,
  {0,180,360,540},{0,0,1,1},OWN,.45f,43,1.1f,.7f,56,1,0,2.4f,72,.22f,1.f,1.1f,0,false,.9f,.11f,1450,.32f,4.1f,6,{3.6f,2.2f,1.55f,1.2f,.97f,.76f},0,.5f,.6f,1},
 {"Dvorotorski wankel","1,3 L, brez batov, brenčanje in streljanje",6,1080,3.9f,9.7f,1000,9000,
  {0,180,360,540,720,900},{0,1,0,1,0,1},{0,1,0,1,0,1},.55f,50,.05f,.7f,66,1,0,1.8f,72,.15f,1.08f,0,0,false,1.5f,.07f,1250,.32f,4.4f,5,{3.5f,2.02f,1.39f,1.f,.76f},0,.7f,.3f,1},
 {"Cruiser V2","1,8 L, kot 45 stopinj, neenakomeren galop",2,720,1.8f,9.5f,800,5500,
  {0,315},{0,1},OWN,.75f,45,.25f,.1f,52,1,0,.75f,48,.22f,.95f,0,0,false,.5f,.09f,380,.33f,3.2f,6,{3.3f,2.3f,1.7f,1.4f,1.17f,1.f},0,.5f,1.f,1},
 {"Superšportni motocikel 4","1,0 L, štirje valji, 14.000 vrt/min",4,720,1.0f,13,1250,14000,
  {0,180,360,540},{0,0,0,0},OWN,.42f,35,.04f,.3f,50,1,0,.7f,54,.12f,1.3f,0,0,false,.5f,.02f,270,.32f,5.2f,6,{2.6f,2.05f,1.7f,1.48f,1.32f,1.2f},0,.9f,.5f,1},
 {"Dvotaktni kros","250 cm³, en valj, resonančni izpuh",1,360,.25f,9,1500,9200,
  {0},{0},OWN,.28f,40,0,.55f,105,1,0,.35f,27,.05f,1.f,0,0,false,.2f,.010f,185,.32f,11.f,5,{2.1f,1.6f,1.3f,1.1f,.92f},0,.8f,.8f,1},
 {"Tovornjak, dizel 6","12,9 L, turbo dizel, trdo klenkanje",6,720,12.9f,17,600,2100,
  {0,120,240,360,480,600},{0,0,0,0,0,0},OWN,.35f,55,.2f,.5f,90,1,0,2.6f,115,.5f,.95f,1.9f,0,true,0,2.2f,16000,.5f,3.4f,8,{11.f,7.7f,5.4f,3.8f,2.7f,1.9f,1.35f,1.f},0,.3f,2.6f,1},
 {"Zvezdasti letalski motor","29,9 L, devet valjev v zvezdi, propeler",9,720,29.9f,6.5f,520,2500,
  {0,80,160,240,320,400,480,560,640},{0,0,1,1,1,1,0,0,0},OWN,.9f,62,.5f,.5f,130,1,0,.7f,130,.05f,.95f,0,.2f,false,.8f,14.f,0,.5f,1,0,{0},3,.3f,.9f,1},
 {"Lovsko letalo V12","27 L, kratki izpuhi, kompresor, propeler",12,720,27.f,6,600,3000,
  {0,60,120,180,240,300,360,420,480,540,600,660},ALT,OWN,.22f,62,.1f,.12f,150,2,0,.12f,150,0,1.f,0,.8f,false,1.2f,11.f,0,.5f,1,0,{0},4,.3f,.8f,1},
};

// Angleška imena in opisi, v istem vrstnem redu kot SPECS.
static const char *const ENGLISH[NENG][2] = {
 {"American V8","5.7 L, cross-plane crank, uneven rumble from both banks"},
 {"Supercharged V8","6.2 L, mechanical supercharger with its typical whine"},
 {"Flat-plane V8","4.5 L, even firing, high revs"},
 {"Exotic V10","5.2 L, even firing, two banks of five cylinders"},
 {"Grand tourer V12","6.5 L, smooth and full, six cylinders per bank"},
 {"Grand Prix V10","3.0 L, Formula car from around 2000, 18,500 rpm"},
 {"Air-cooled flat six","3.6 L, six horizontal cylinders, fan noise"},
 {"Turbo straight six","3.0 L, turbocharger, blow-off when you lift"},
 {"Rally five-cylinder","2.1 L turbo, fires every 144 degrees, raspy voice"},
 {"Hot hatch four","2.0 L, four cylinders, loves to rev"},
 {"Turbo boxer four","2.5 L, unequal-length headers, pulsing rumble"},
 {"Twin-rotor rotary","1.3 L, no pistons, buzzing and popping"},
 {"Cruiser V-twin","1.8 L, 45 degree angle, uneven gallop"},
 {"Superbike four","1.0 L, four cylinders, 14,000 rpm"},
 {"Two-stroke dirt bike","250 cc, single cylinder, tuned expansion chamber"},
 {"Semi-truck diesel six","12.9 L, turbo diesel, hard clatter"},
 {"Radial aircraft engine","29.9 L, nine cylinders in a star, propeller"},
 {"Fighter plane V12","27 L, short exhaust stubs, supercharger, propeller"},
};

struct Rng {
  uint32_t s = 0x9E3779B9u;
  float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.f / 16777216.f); }
  float bi() { return uni() * 2 - 1; }
  float gauss() { return (uni() + uni() + uni() + uni() - 2.f) * 1.73f; }
};

struct LP { float z = 0; float operator()(float x, float a) { return z += a * (x - z); } };

struct Mode {  // resonanca bloka ali kabine
  float b = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void set(float f, float q, float sr) {
    float w = 2 * PI * f / sr, al = std::sin(w) / (2 * q), n = 1 / (1 + al);
    b = al * n; a1 = -2 * std::cos(w) * n; a2 = (1 - al) * n;
  }
  float operator()(float x) {
    float y = b * (x - x2) - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y; return y;
  }
};

// Cev kot dvosmerni valovod. Močan val potuje hitreje od šibkega, zato se
// čelo strmi: od tod raskavost pri polnem plinu.
struct Pipe {
  static constexpr int N = 2048;
  float f[N], b[N], len = 10, area = 1e-3f, y = 1, g = .99f, a = .7f, fo = 0, bo = 0;
  LP lf, lb; int w = 0;
  void set(float L, float A, float c, float sr, float loss, float bright) {
    len = clampf(L / c * sr, 2.5f, N / 2.f); area = A; y = A / c;
    g = std::exp(-loss * L); a = bright; fo = bo = lf.z = lb.z = 0; w = 0;
    for (int i = 0; i < N; i++) f[i] = b[i] = 0;
  }
  float tap(const float *q, float d) const {
    int i = (int)d; float fr = d - i;
    float s0 = q[(w - i) & (N - 1)], s1 = q[(w - i - 1) & (N - 1)];
    return s0 + (s1 - s0) * fr;
  }
  void read() {
    float d = len - 1;
    float s = clampf(.86f * fo / PATM, -.25f, .5f);
    fo = lf(tap(f, d / (1 + s)) * g, a);
    bo = lb(tap(b, d) * g, a);
  }
  void write(float x, float z) { w = (w + 1) & (N - 1); f[w] = x; b[w] = z; }
};

struct Cyl {
  float off, p, m, fresh, V, q, x, adv, dur, prevP; bool lit, burning; float lastDeg;
};

enum Ctl { GAS, BRAKE, CLUTCH, HOLD, GEAR_UP, GEAR_DOWN, AUTOBOX, TRACTION, IGNITION, AUTODRIVE, MIC, VOLUME, BLIP };

class Engine {
  static constexpr float JET = .09f, TURB = .03f;  // šum curka na izpuhu in vrtinčenje ob ventilih

 public:
  float state[NSTATE];

  void init(float sampleRate) { sr = sampleRate; dt = 1 / sr; volume = .8f; mic = 0; autobox = true; tc = true; select(3); }

  void select(int n) {
    idx = ((n % NENG) + NENG) % NENG; s = &SPECS[idx];
    const Spec &e = *s;
    two = e.cycle == 360; k = two ? 1 : 2; degs = two ? 360 : 720;
    cyc = e.cycle * PI / 180; Vd = e.liters * 1e-3f / e.cyl; Vc = Vd / (e.comp - 1);
    float bore = std::pow(4 * Vd / PI, 1.f / 3), Ab = PI / 4 * bore * bore;
    Aex = Ab * .12f * e.cam; Ain = Ab * .17f * e.cam;
    float c = e.diesel ? 480 : 545; cEx = c;
    nPrim = 0;
    for (int i = 0; i < e.cyl; i++) {
      Cyl &y = cy[i]; y = Cyl();
      y.off = 1 - e.fire[i] / e.cycle; y.p = PATM; y.V = Vc + Vd; y.m = PATM * y.V / (R * 320); y.fresh = y.m; y.prevP = PATM;
      int j = e.pipe[i]; if (j + 1 > nPrim) nPrim = j + 1;
      pbank[j] = e.tails == 2 || e.collL > .11f ? e.bank[i] : 0;
      int h = (i * 5 + 3) % 7;
      float L = e.primL * (1 + e.spread * (h / 6.f - .5f));
      if (e.cyl == 4 && e.spread > 1) L = e.primL * (e.bank[i] ? 1.9f + .2f * (i & 1) : .8f + .2f * (i & 1));
      prim[j].set(L, area(e.primD), c, sr, .06f, bright(9000)); fuel[j] = popEnv[j] = 0;
    }
    nColl = 1; for (int i = 0; i < e.cyl; i++) if (pbank[e.pipe[i]]) nColl = 2;
    bool t = e.turbo > 0;
    for (int i = 0; i < 2; i++) {
      coll[i].set(e.collL * (1 + .06f * i), area(e.collD), c * .97f, sr, .06f, bright(t ? 3800 : 9000));
      float D = e.tailD, L = e.tailL * (1 + .05f * i), mf = e.muffler;
      // zadnji del: cev, prekat dušilca, cev
      float cut = lerp(8500, 1800, mf);
      seg[i][0].set(L * .5f, area(D), c * .92f, sr, .07f, bright(cut * 1.6f));
      seg[i][1].set(two ? .18f : .22f + .3f * mf, area(D) * (two ? 9.f : 1 + 5 * mf), c * .88f, sr, .2f + 1.6f * mf, bright(cut));
      seg[i][2].set(L * .4f, area(two ? 26 : D), c * .85f, sr, .07f, bright(cut * 1.6f));
      rl[i].z = mo[i] = 0; nz[i].z = 0;
    }
    float ra = std::sqrt(area(two ? 26 : e.tailD) / PI);
    aR = bright(clampf(c / (2 * PI * ra) * 1.1f, 600, 12000));
    aAir = bright(lerp(5200, 1700, clampf(e.muffler * 2, 0, 1)));
    Vp = e.liters * 1e-3f * (e.cam > 1.25f ? .7f : 1.3f); pm = PATM; pf = 1;
    Ath = e.liters * 1e-3f * e.red / (two ? 60 : 120) / 75;
    float As = Ath * 1.2f; snork.set(.18f + .06f * std::cbrt(e.liters), As, 345, sr, .3f, bright(5000)); inl.z = inm = 0;
    inA = bright(2500);
    static const float mf[5] = {310, 720, 1250, 2300, 3900};
    float sc = std::pow(5.f / e.liters, .22f);
    for (int i = 0; i < 5; i++) blk[i].set(clampf(mf[i] * sc, 80, sr * .4f), 5 + i, sr);
    cab[0].set(62, 2.5f, sr); cab[1].set(118, 3, sr); cab[2].set(210, 2, sr);
    om = 0; phase = .3f; idleA = idleHold = e.diesel ? .13f : .06f; thr = pedal = 0; gear = 0; shiftT = 0; v = ww = 0; running = false; ign = false; crank = 0;
    spool = 0; bov = 0; whine = whine2 = propPh = fanPh = startPh = 0; tq = tqS = 0; lastThr = 0; adT = 0; adS = 0; adGas = adBrake = 0; cut = false; hold = -1; blip = 0;
    lvl = 0; comp = 1; dcL = dcR = pxL = pxR = 0; envD = 0;
    for (float &x : rv) x = 0;
    rp = 0;
    Tmax = e.liters * (e.turbo > 0 ? 100 * (1 + e.turbo * .7f) : 100 * (1 + e.blower * .8f)) * (two ? 1.6f : 1);
    fillState();
  }

  void ctl(int id, float x) {
    switch (id) {
      case GAS: gasIn = clampf(x, 0, 1); if (x > 0) { hold = -1; } break;
      case BRAKE: brakeIn = clampf(x, 0, 1); break;
      case CLUTCH: clutchIn = clampf(x, 0, 1); break;
      case HOLD: hold = x; break;
      case GEAR_UP: shift(1); break;
      case GEAR_DOWN: shift(-1); break;
      case AUTOBOX: autobox = x > .5f; break;
      case TRACTION: tc = x > .5f; break;
      case IGNITION: if (x > .5f) { ign = true; if (!running) crank = 3.f; } else { ign = running = false; crank = 0; } break;
      case AUTODRIVE: autodrive = x > .5f; adT = 0; adS = 0; if (autodrive && !running) ctl(IGNITION, 1); if (!autodrive) adGas = adBrake = 0; break;
      case MIC: mic = (int)x; break;
      case VOLUME: volume = clampf(x, 0, 1); break;
      case BLIP: blip = .22f; break;
    }
  }

  void render(float *out, int n) {
    slow(n * dt);
    for (int i = 0; i < n; i++) step(out[2 * i], out[2 * i + 1]);
    fillState();
  }

  const Spec &spec() const { return *s; }
  int index() const { return idx; }
  bool isRunning() const { return running; }

 private:
  const Spec *s = SPECS; int idx = 0;
  float sr = 48000, dt = 1 / 48000.f, volume = .8f;
  bool two = false, autobox = true, tc = true, autodrive = false, running = false, ign = false, cut = false;
  int k = 2, nPrim = 1, nColl = 1, mic = 0, gear = 0, pbank[MAXC];
  float degs, cyc, Vd, Vc, Aex, Ain, cEx, Vp, pm, pf = 1, Ath, aR, inA, inm;
  Cyl cy[MAXC]; Pipe prim[MAXC], coll[2], seg[2][3], snork;
  LP rl[2], nz[2], airL[2];  float aAir = .5f; LP inl, bovL, nI; float mo[2], fuel[MAXC], popEnv[MAXC], popL[MAXC] = {};
  Mode blk[5], cab[3];
  float om = 0, phase = 0, idleA = 0, idleHold = 0, thr = 0, pedal = 0, gasIn = 0, brakeIn = 0, clutchIn = 0, hold = -1, blip = 0;
  float crank = 0, spool = 0, bov = 0, whine = 0, whine2 = 0, propPh = 0, fanPh = 0, startPh = 0, tq = 0, tqS = 0, lastThr = 0;
  float v = 0, ww = 0, shiftT = 0, shiftWait = 0, adT = 0, adGas = 0, adBrake = 0, Tmax = 500, slip = 0; int adS = 0;
  float lvl = 0, comp = 1, dcL = 0, dcR = 0, pxL = 0, pxR = 0, envD = 0, tick = 0, hpI = 0;
  static constexpr int RN = 8192; float rv[RN]; int rp = 0; LP rvL, rvR, cbL, cbR, mL;
  Rng rng;

  static float area(float mm) { return PI / 4 * mm * mm * 1e-6f; }
  float bright(float fc) const { return 1 - std::exp(-2 * PI * fc / sr); }
  float rpm() const { return om * 30 / PI; }

  void shift(int d) {
    if (s->prop || !s->gears) return;
    int g = gear + d; if (g < 0 || g > s->gears) return;
    if (d < 0 && g > 0 && v / s->wheel * s->ratio[g - 1] * s->final_ * 30 / PI > s->red * 1.05f) return;
    if (d < 0 && g > 0 && v > 3) blip = .16f;
    gear = g; shiftT = s->mass > 5000 ? .45f : s->cam > 1.25f ? .05f : .14f; shiftWait = shiftT + .5f;
  }

  // Počasne stvari: voznik, menjalnik, turbina.
  void slow(float T) {
    const Spec &e = *s; float r = rpm();
    if (autodrive && running) drive(T);
    float want = gasIn; if (hold >= 0 && gasIn <= 0) want = hold;
    if (autodrive) want = adGas;
    if (blip > 0) { blip -= T; want = blip > 0 ? .85f : want; }
    pedal = want;
    if (shiftWait > 0) shiftWait -= T;
    if (autobox && !e.prop && running && shiftWait <= 0) {
      float br = autodrive ? adBrake : brakeIn;
      if (gear == 0 && want > .05f && br <= 0 && autodrive) shift(1);
      else if (gear > 0) {
        float up = lerp(.42f, .955f, clampf(want * 1.1f, 0, 1)), dn = lerp(.24f, .5f, want);
        if (e.diesel) { up = lerp(.6f, .88f, want); dn = lerp(.42f, .55f, want); }
        float lock = std::fabs(om - ww * e.ratio[gear - 1] * e.final_) / (om + 1);
        if (r > up * e.red && lock < .04f && gear < e.gears && v > 1.5f && slip < .3f) shift(1);
        else if (r < dn * e.red && gear > 1) shift(-1);
        else if (v < .6f && br > 0 && gear == 1 && autodrive) shift(-1);
      }
    }
    if (e.turbo > 0) {
      float tgt = clampf(r / e.red * 1.9f, 0, 1) * clampf(thr * 1.2f, 0, 1) * (running ? 1 : 0);
      spool += (tgt - spool) * T / (tgt > spool ? .45f : .8f);
      if (lastThr - thr > .06f * T * 60 * .5f && spool > .35f && thr < .35f && bov < .05f) bov = spool;
    }
    lastThr = thr;
  }

  void drive(float T) {
    const Spec &e = *s; adT += T;
    auto next = [&](int n) { adS = n; adT = 0; };
    adBrake = 0;
    if (e.prop) {
      adGas = adS == 0 ? 0 : adS == 1 ? clampf(adT / 7, 0, 1) : adS == 2 ? 1 : clampf(1 - adT / 4, 0, 1);
      static const float d[4] = {3, 8, 5, 8}; if (adT > d[adS]) next((adS + 1) & 3);
      return;
    }
    switch (adS) {
      case 0: adGas = 0; if (adT > 2) next(1); break;
      case 1: { float t = std::fmod(adT, 1.1f); adGas = t < .22f ? .8f : 0; if (adT > 2.8f) next(2); break; }
      case 2: adGas = 1; if (gear >= (e.diesel ? 6 : e.gears > 4 ? 5 : 4) && rpm() > .9f * e.red) next(3); if (adT > 26) next(3); break;
      case 3: adGas = 0; if (adT > 2.5f) next(4); break;
      case 4: adGas = .45f; if (adT > 3) next(5); break;
      case 5: adGas = 0; adBrake = .6f; if (v < .5f) { gear = 0; next(0); } break;
    }
  }

  // Pretok skozi zožitev: enačba je rešena hkrati z odzivom cevi (Z), zato je stabilna.
  static float orifice(float CdA, float pu, float Tu, float pd, float Td, float Z) {
    float D = pu - pd; bool rev = D < 0; float ph = rev ? pd : pu, T = rev ? Td : Tu; if (rev) D = -D;
    float lim = .75f * ph; if (D > lim) D = lim;  // zadušen tok
    float kk = CdA * CdA * 2 * ph / (R * T) * (1 - .35f * D / ph), b = kk * Z;
    float mdot = .5f * (std::sqrt(b * b + 4 * kk * D) - b);
    return rev ? -mdot : mdot;
  }

  static float lift(float d, float a, float b) {
    if (d <= a || d >= b) return 0;
    float q = std::sin(PI * (d - a) / (b - a)); q *= q; return q * (2 - q);
  }

  void step(float &L, float &Ro) {
    const Spec &e = *s; const float r = rpm(), rn = r / e.red;
    thr += (pedal - thr) * dt / .035f;

    // --- vžig, zaganjač, omejevalnik ---
    if (crank > 0) {
      crank -= dt; if (r > e.idle * .75f) { running = true; crank = 0; } else if (crank <= 0 && !running) ign = false;
    }
    if (running && r < e.idle * .22f) running = false, ign = false;
    if (r > e.red * 1.015f) cut = true; else if (r < e.red * .985f) cut = false;
    bool spark = ign && !cut && !(tc && slip > .16f && rng.uni() < .8f) && !(shiftT > 0 && pedal > .3f && gear > 1);

    // --- prosti tek ---
    float err = (e.idle - r) / e.idle;
    if (r > e.idle * 1.7f) idleA += (idleHold - idleA) * dt * 4; else if (thr < .05f) { idleHold += (idleA - idleHold) * dt * .5f; idleA = clampf(idleA + clampf(err, -.5f, .5f) * dt * (std::fabs(err) > .3f ? .25f : .07f), .0f, .5f); }
    float closed = clampf(idleA + clampf(err, -.3f, .6f) * (e.diesel ? .5f : .10f) + clampf(err - .15f, 0, .5f) * 1.2f, .004f, .7f);

    // --- sesanje ---
    float pBoost = PATM * (1 + e.turbo * spool * spool);
    if (e.blower > 0 && !e.prop) pBoost = PATM;  // kompresor je za loputo
    float Ta = 305;
    snork.read();
    float open = e.diesel ? 1.f : clampf(closed * .22f + std::pow(thr, 1.7f), 0, 1);
    float Zs = 1 / snork.y, Zp = R * Ta * dt / Vp;
    float pin = pBoost + 2 * snork.bo;
    float mt = orifice(Ath * open * .8f, pin, Ta, pm, Ta, Zs + Zp);
    snork.write(snork.bo - Zs * mt, 0);
    // odprti konec sesalne cevi
    { float x = snork.fo, rf = -inl(x, inA) * .93f; snork.b[snork.w] = rf; float mi = (x - rf) * snork.y; hpI = (mi - inm) * sr / (4 * PI); inm = mi; }
    pm += Zp * mt;
    if (mt > 0) pf += (1 - pf) * clampf(Zp * mt / pm, 0, 1);  // delež svežega zraka v zbiralniku
    float blow = 1; if (e.blower > 0) blow = 1 + e.blower * clampf(rn * 1.4f, 0, 1) * (e.prop ? clampf(thr + .1f, 0, 1) : 1);

    // --- ročična gred ---
    phase += om * dt / cyc; if (phase >= 1) phase -= 1;
    float inj[MAXC] = {}, knock = 0, tg = 0;
    for (int j = 0; j < nPrim; j++) prim[j].read();
    float dadth = 2 * PI * k / cyc;

    for (int i = 0; i < e.cyl; i++) {
      Cyl &c = cy[i];
      float ph = phase + c.off; ph -= (int)ph;
      float al = 2 * PI * k * ph, sn = std::sin(al), cs = std::cos(al);
      float V = Vc + Vd * .5f * (1 - cs + .14f * sn * sn), dVda = Vd * .5f * (sn + .28f * sn * cs);
      float dV = V - c.V; c.V = V;
      float T = clampf(c.p * V / (c.m * R), 200, 3200);
      c.p -= GAM * c.p * dV / V;
      c.p -= c.p * clampf((T - 420) / T, -.5f, 1) * dt * (e.diesel ? 6.f : 9.f + 14.f * rn);  // hlajenje sten

      float d = ph * degs, ds = d + 60; if (ds >= degs) ds -= degs;
      if (ds < c.lastDeg) {  // nov delovni takt
        float air = c.fresh, res = clampf(1 - c.fresh / c.m, 0, 1);
        c.lit = false; c.q = 0; c.x = 0;
        float q = air * 2.85e6f * .74f;
        if (e.diesel) {
          float f = clampf(closed * .55f + thr * (.22f + .78f * clampf(pBoost / PATM - .3f, 0, 1.3f)), 0, 1);
          if (r > e.idle * 1.35f && thr < .02f) f = 0;
          if (r > e.red * .97f) f *= clampf((e.red * 1.03f - r) / (e.red * .06f), 0, 1);
          if (ign && f > 0) { c.lit = true; c.q = q * .72f * f * (1 + .05f * rng.gauss()); c.adv = 60 - 3 + 1.2f * rng.gauss(); c.dur = 62; }
        } else {
          float over = thr < .03f && r > e.idle * 1.7f ? 1.f : 0.f;
          float miss = over * .72f + clampf(res - .5f, 0, .5f) * .25f;
          if (two) miss = clampf(.4f - thr, 0, .4f) * .7f * clampf(r / e.idle - .75f, 0, 1) * 1.6f;  // dvotaktni prazni tek šteka
          if (spark && rng.uni() > miss) {
            c.lit = true; c.q = q * (1 + (.03f + (e.cyl == 8 ? .16f : .10f) * res) * rng.gauss());
            if (thr < .05f && !two) c.q *= clampf(.9f + err * 1.8f, .35f, 1.25f);  // zamik vžiga umiri prosti tek
            float adv = 14 + 20 * clampf(rn * 1.8f, 0, 1) + 10 * res - (over > 0 ? 28 : 0);
            c.adv = 60 - adv + 2.f * rng.gauss(); c.dur = (48 + 24 * res + 10 * rn) * (1 + .06f * rng.gauss());
          } else if (ign) fuel[e.pipe[i]] += air * (over > 0 ? .5f : .9f) * e.pops;
        }
      }
      c.lastDeg = ds;
      if (c.lit) {
        float u = (ds - c.adv) / c.dur;
        if (u > 0) {
          if (c.x == 0) c.fresh *= .02f;
          float x = u >= 1.1f ? 1 : 1 - std::exp(-5 * u * u * u);
          if (e.diesel) { float w = clampf(u * 7, 0, 1); x = .3f * w * w * (3 - 2 * w) + .7f * (u >= 1.2f ? 1 : 1 - std::exp(-4.5f * u * std::sqrt(u))); }
          c.p += (GAM - 1) / V * c.q * (x - c.x); c.x = x;
          if (u > 1.25f) c.lit = false;
        }
      }

      // ventili oziroma kanali
      int j = e.pipe[i]; float w = (e.cam - 1) * 60;
      float le = two ? lift(d, 88, 272) : lift(d, (e.cycle > 1000 ? 108 : 138) - w, 372 + w);
      float li = two ? lift(d, 118, 242) : lift(d, 348 - w, 578 + w);
      T = clampf(c.p * V / (c.m * R), 200, 3200);
      float Yc = GAM * R * dt / V;
      if (le > 0) {
        float Z = 1 / prim[j].y, back = PATM + 2 * prim[j].bo;
        float md = orifice(Aex * le * (two ? 2.2f : 1), c.p, T, back, 750, Z + Yc * T);
        inj[j] += md; float dm = md * dt;
        if (md > 0) { c.fresh -= c.fresh * clampf(dm / c.m, 0, .5f); c.p -= Yc * T * md; } else c.p -= Yc * 750 * md;
        c.m -= dm;
      }
      if (li > 0) {
        float pu = pm * blow; if (two) pu = pm + PATM * .32f * clampf(rn * 1.3f, .55f, 1);
        // zagon zraka v sesalni cevi polni valj tudi po spodnji legi
        pu *= 1 + .16f * rn * (e.cam - .6f) * clampf((d - (two ? 180 : 440)) / 80, 0, 1);
        float md = orifice(Ain * li * (two ? 2.f : 1), pu, 330, c.p, T, Yc * 330 + Zp);
        float dm = md * dt; pm -= Zp * md * .95f; c.m += dm;
        if (md > 0) { c.fresh += dm * pf; c.p += Yc * 330 * md; } else { pf += (c.fresh / c.m - pf) * clampf(-Zp * md / pm, 0, 1); c.fresh += c.fresh * clampf(dm / c.m, -.5f, 0); c.p += Yc * T * md; }
      }
      c.m = clampf(c.m, 1e-7f, 1); c.p = clampf(c.p, 3000, 3e7f); c.fresh = clampf(c.fresh, 0, c.m);
      tg += (c.p - PATM) * dVda * dadth;
      float dp = c.p - c.prevP; c.prevP = c.p; knock += dp;
      if (li > 0 && li < .02f && d > 400 && !two) tick = .9f * tick + .1f * rng.bi() * rn;
    }
    pm = clampf(pm, 8000, 6e5f);

    // --- izpušni sistem ---
    float cj[2] = {}, cy_[2] = {};
    for (int j = 0; j < nPrim; j++) {
      Pipe &p = prim[j];
      // nezgorelo gorivo občasno poči v izpuhu
      if (fuel[j] > 0 && rng.uni() < dt * 14.f) { popEnv[j] = clampf(fuel[j] / (Vd * 1.2f) * 1.6f, 0, 1.3f); fuel[j] = 0; }
      if (popEnv[j] > 1e-4f) { popEnv[j] *= 1 - dt * 700; popL[j] += .25f * (popEnv[j] * (1 + .8f * rng.bi()) - popL[j]); inj[j] += popL[j] * 42000 * p.y; }
      int b = pbank[j]; cj[b] += p.y * p.fo; cy_[b] += p.y;
    }
    for (int i = 0; i < nColl; i++) { coll[i].read(); cj[i] = 2 * (cj[i] + coll[i].y * coll[i].bo) / (cy_[i] + coll[i].y); }
    for (int j = 0; j < nPrim; j++) { Pipe &p = prim[j]; float turb = rng.bi() * inj[j] * TURB; p.write(p.bo + (inj[j] + turb) / p.y + 1e-5f * rng.bi(), cj[pbank[j]] - p.fo); }
    int nt = nColl == 2 && e.tails == 2 ? 2 : 1;
    for (int t = 0; t < nt; t++) for (auto &g : seg[t]) g.read();
    float ex[2] = {};
    if (nt == 2) {
      float o[2], all = 0, ay = 0;
      for (int t = 0; t < 2; t++) { float n = coll[t].y * coll[t].fo + seg[t][0].y * seg[t][0].bo, q = coll[t].y + seg[t][0].y; o[t] = 2 * n / q; all += n; ay += q; }
      all = 2 * all / ay;
      for (int t = 0; t < 2; t++) { float J = lerp(o[t], all, e.cross); coll[t].write(cj[t] - coll[t].bo, J - coll[t].fo); ex[t] = J - seg[t][0].bo; }
    } else {
      float n = seg[0][0].y * seg[0][0].bo, q = seg[0][0].y;
      for (int i = 0; i < nColl; i++) { n += coll[i].y * coll[i].fo; q += coll[i].y; }
      float J = 2 * n / q;
      for (int i = 0; i < nColl; i++) coll[i].write(cj[i] - coll[i].bo, J - coll[i].fo);
      ex[0] = J - seg[0][0].bo;
    }
    float rad[2] = {};
    for (int t = 0; t < nt; t++) {
      Pipe *g = seg[t];
      float j1 = 2 * (g[0].y * g[0].fo + g[1].y * g[1].bo) / (g[0].y + g[1].y);
      float j2 = 2 * (g[1].y * g[1].fo + g[2].y * g[2].bo) / (g[1].y + g[2].y);
      float f0 = g[0].fo, f1 = g[1].fo, b1 = g[1].bo, b2 = g[2].bo, x = g[2].fo;
      float rf = -.97f * rl[t](x, aR);
      g[0].write(ex[t], j1 - f0); g[1].write(j1 - b1, j2 - f1); g[2].write(j2 - b2, rf);
      float md = (x - rf) * g[2].y, u = clampf(md / (.5f * g[2].area), -400, 400);
      rad[t] = (md - mo[t]) * sr / (4 * PI) + nz[t](rng.bi(), .35f) * u * std::fabs(u) * g[2].area * JET;
      mo[t] = md;
      rad[t] = airL[t](rad[t], aAir);  // razdalja in zrak zgladita visoke tone
    }
    if (nt == 1) rad[1] = rad[0];

    // --- navor in vozilo ---
    float fm = (.55f + .35f * rn + .55f * rn * rn) * 1e5f * (e.diesel ? 1.5f : e.cam > 1.25f ? .8f : 1);
    float Tf = fm * Vd * e.cyl / cyc * clampf(om * .3f, 0, 1);
    if (e.blower > 0) Tf += Tmax * .1f * rn * rn;
    float Tn = tg - Tf, Tc = 0;
    if (crank > 0 && !running) Tn += clampf((26 - om) * .25f, 0, 1) * (e.liters / e.cyl * 160 + e.liters * 25 + 12);
    tq += (tg - Tf - tq) * dt * 12;
    if (shiftT > 0) shiftT -= dt;
    if (e.prop) { float wr = e.red * PI / 30; Tc = Tmax * .52f * (om / wr) * (om / wr); }
    else {
      float G = gear ? e.ratio[gear - 1] * e.final_ : 0, Iw = e.mass > 5000 ? 60 : e.mass < 500 ? .6f : 2.6f;
      if (gear && shiftT <= 0) {
        float bite = clampf((r - e.idle * .95f - thr * .28f * (e.red - e.idle)) / (e.idle * .5f + .12f * e.red), 0, 1);
        if (ww * G > om * .92f) bite = clampf((r - e.idle * .85f) / (e.idle * .4f), 0, 1);
        float cap = Tmax * 2 * bite * (1 - clutchIn), Ie = 1 / (1 / e.inertia + G * G / Iw);
        float K = std::fmin(Tmax * .4f, .1f * Ie / dt);
        Tc = clampf((om - ww * G) * K, -cap, cap);
      }
      float br = autodrive ? adBrake : brakeIn, N = e.mass * 9.81f, vs = ww * e.wheel;
      slip = (vs - v) / std::fmax(v, 4.f);
      float Fx = N * (e.mass < 5000 ? 1.f : .7f) * clampf(slip * 9, -1, 1) * (1 - .25f * clampf(std::fabs(slip) - .15f, 0, 1));
      ww += (Tc * G * .92f - Fx * e.wheel - (br * N * 1.0f * e.wheel + N * .012f * e.wheel) * clampf(ww * 4, -1, 1)) / Iw * dt;
      float cda = e.mass > 5000 ? 5.5f : e.mass < 500 ? .4f : .68f;
      v += (Fx - .6f * cda * v * v) / (e.mass) * dt; if (v < 0) v = 0;
    }
    om += (Tn - Tc) / e.inertia * dt; if (om < 0) om = 0;

    // --- mehanski in dodatni zvoki ---
    float kn = knock * 1.1e-4f * (e.diesel ? 1.f : .35f) + tick * 1.5f, mech = 0;
    static const float mg[5] = {.7f, 1, .9f, .7f, .5f};
    for (int i = 0; i < 5; i++) mech += blk[i](kn) * mg[i];
    mech *= e.mech * 6;
    float nn = rng.bi(), extra = 0;
    if (e.blower > 0 && !e.prop) {
      whine += om * 2.1f * 4 * dt; if (whine > 2 * PI) whine -= 2 * PI;
      float a = (.15f + .85f * thr) * rn * rn * 2.6f;
      extra += a * (std::sin(whine) + .55f * std::sin(2 * whine + .4f) + .22f * std::sin(3 * whine) + .12f * nn);
    }
    if (e.turbo > 0) {
      whine2 += 2 * PI * (900 + 8200 * spool) * dt; if (whine2 > 2 * PI) whine2 -= 2 * PI;
      extra += spool * spool * (.16f * std::sin(whine2) + .5f * nI(nn, .5f) * spool);
      if (bov > .001f) { bov *= 1 - dt * 5.5f; fanPh += 2 * PI * 24 * dt; if (fanPh > 2 * PI) fanPh -= 2 * PI;
        extra += bovL(nn, .45f) * bov * 7 * (.65f + .35f * std::sin(fanPh)); }
    }
    if (idx == 6) { fanPh += om * 1.6f * 11 * dt; if (fanPh > 2 * PI) fanPh -= 2 * PI; extra += rn * rn * (.5f * std::sin(fanPh) + .5f * nI(nn, .3f)) + .1f * rn * nI.z; }
    if (crank > 0 && !running) { startPh += 2 * PI * (260 + om * 14) * dt; if (startPh > 2 * PI) startPh -= 2 * PI; float q = startPh / PI - 1; extra += (q * .5f + .4f * std::sin(startPh * 3)) * 1.1f; }
    float prop = 0;
    if (e.prop) {
      propPh += om * .5f * e.prop * dt; if (propPh > 2 * PI) propPh -= 2 * PI;
      float a = rn * rn, c1 = std::cos(propPh), sharp = std::exp(6 * (c1 - 1));
      prop = a * (14 * (sharp - .23f) + 9 * nI(nn, .12f) * (.35f + sharp));
    }

    // --- mikrofon in prostor ---
    float ea = rad[0], eb = rad[1], in = hpI * e.intake * 1.5f, side = nt == 2 ? .72f : .5f;
    float l, q;
    if (mic == 0) { float o = in * .6f + mech * .6f + extra * .8f + prop; l = ea * side + eb * (1 - side) + o; q = eb * side + ea * (1 - side) + o; }
    else if (mic == 1) {
      float m = (ea + eb) * .5f; float o = cbL(m, .055f); o = .8f * o + 1.6f * (cab[0](m) + cab[1](m)) + 1.0f * cab[2](m) + cbR(in * 1.3f + mech + extra + prop * .6f, .16f) * .9f;
      l = q = o;
    } else if (mic == 2) { float o = in * 2.4f + mech * 2.4f + extra * 1.6f + prop * .5f + .22f * mL(ea + eb, .25f); l = q = o; }
    else { l = ea * 1.3f + .1f * eb; q = eb * 1.3f + .1f * ea; }

    // odboj od tal in okolice
    rp = (rp + 1) & (RN - 1);
    auto tap = [&](float ms) { return rv[(rp - (int)(ms * .001f * sr)) & (RN - 1)]; };
    float wet = mic == 0 ? 1 : mic == 1 ? .25f : .4f;
    float a1 = tap(23.1f), a2 = tap(31.7f), a3 = tap(43.9f), a4 = tap(61.3f);
    rv[rp] = (l + q) * .5f + rvL((a4 * .30f - a2 * .22f + a3 * .2f), .3f);
    float g1 = tap(2.3f);
    l += wet * (.28f * g1 + .20f * a1 - .14f * a3); q += wet * (.28f * g1 + .20f * a2 - .14f * a4);

    // enosmerna komponenta ven, blago izenačevanje glasnosti, mehka omejitev
    float hp = 1 - 2 * PI * 18 / sr;
    dcL = l - pxL + hp * dcL; pxL = l; dcR = q - pxR + hp * dcR; pxR = q;
    float pw = .5f * (dcL * dcL + dcR * dcR);
    envD += (pw - envD) * dt * (pw > envD ? 12 : 2.5f);
    float g = GAIN[idx] * std::pow(envD * GAIN[idx] * GAIN[idx] + 1e-4f, -.22f) * volume * .42f;
    L = sat(dcL * g); Ro = sat(dcR * g);
  }

  static float sat(float x) { float a = std::fabs(x); if (a < .6f) return x; float y = .6f + .38f * std::tanh((a - .6f) / .38f); return x < 0 ? -y : y; }

  void fillState() {
    const Spec &e = *s;
    float *o = state; o[0] = rpm(); o[1] = v * 3.6f; o[2] = tq * om / 1000; o[3] = tq; o[4] = (e.diesel ? PATM * (1 + e.turbo * spool * spool) : pm * (e.blower > 0 ? 1 + e.blower * clampf(rpm() / e.red * 1.4f, 0, 1) : 1)) / 1e5f;
    o[5] = (float)gear; o[6] = running ? 2 : crank > 0 ? 1 : 0; o[7] = thr; o[8] = autodrive ? adBrake : brakeIn; o[9] = clutchIn; o[10] = slip; o[11] = cut; o[12] = autodrive; o[13] = spool; o[14] = phase; o[15] = (float)idx;
    for (int i = 0; i < MAXC; i++) {
      float *c = o + 16 + i * 4; if (i >= e.cyl) { c[0] = c[1] = c[2] = c[3] = 0; continue; }
      c[0] = (cy[i].V - Vc) / Vd; c[1] = cy[i].p / 1e5f; c[2] = cy[i].lit ? cy[i].x : 0; c[3] = phase + cy[i].off - (int)(phase + cy[i].off);
    }
  }

  static const float GAIN[NENG];
};

// Izmerjeno z orodjem test.cpp, da so motorji primerljivo glasni.
#include "gain.inc"

}  // namespace motor
