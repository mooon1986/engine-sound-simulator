// Most med jedrom in brskalnikom.
#include "engine.hpp"
#define API(n) extern "C" __attribute__((export_name(#n)))
static motor::Engine E; static float buf[2048];
API(init) void es_init(float sr) { E.init(sr); }
API(select) void es_select(int n) { E.select(n); }
API(ctl) void es_ctl(int id, float v) { E.ctl(id, v); }
API(render) float *es_render(int n) { E.render(buf, n > 1024 ? 1024 : n); return buf; }
API(state) float *es_state() { return E.state; }
API(count) int es_count() { return motor::NENG; }
API(name) const char *es_name(int i) { return motor::SPECS[i].name; }
API(desc) const char *es_desc(int i) { return motor::SPECS[i].desc; }
API(name_en) const char *es_name_en(int i) { return motor::ENGLISH[i][0]; }
API(desc_en) const char *es_desc_en(int i) { return motor::ENGLISH[i][1]; }
API(cyls) int es_cyls(int i) { return motor::SPECS[i].cyl; }
API(cycle) float es_cycle(int i) { return motor::SPECS[i].cycle; }
API(red) float es_red(int i) { return motor::SPECS[i].red; }
API(bank) int es_bank(int i, int c) { return motor::SPECS[i].bank[c]; }
API(prop) float es_prop(int i) { return motor::SPECS[i].prop; }
