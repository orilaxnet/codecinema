// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// stock.cpp - see stock.h
#include "stock.h"
#include <map>
typedef uint16_t u16;
#include <mutex>
#include <sstream>
#ifndef PEOPLE_DAT
#define PEOPLE_DAT "people/people.dat"
#endif
#ifdef __APPLE__
__asm__(".const_data\n.globl _people_dat\n.p2align 4\n_people_dat:\n.incbin \"" PEOPLE_DAT "\"\n.globl _people_end\n_people_end:\n.byte 0\n.text\n");
#else
__asm__(".section .rodata\n.globl people_dat\n.p2align 4\npeople_dat:\n.incbin \"" PEOPLE_DAT "\"\n.globl people_end\npeople_end:\n.byte 0\n.text\n");
#endif
extern "C" const u8 people_dat[], people_end[];
[[noreturn]] static void broken_file(const char* w) { fprintf(stderr, "people.dat: %s\n", w); exit(2); }

// deflate (RFC 1951), reading side
static vector<u8> inflate(const u8* s, size_t n, size_t want) {
  vector<u8> out; out.reserve(want); size_t at = 0; u64 bb = 0; int nb = 0;
  auto bits = [&](int k) { while (nb < k) { bb |= u64(at < n ? s[at] : 0) << nb; at++; nb += 8; } u32 v = u32(bb & ((1ull << k) - 1)); bb >>= k; nb -= k; return v; };
  struct Code { u16 count[16] = {}, sym[320] = {}; void make(const u8* len, int m) { memset(count, 0, sizeof count); for (int i = 0; i < m; i++) count[len[i]]++; count[0] = 0; u16 off[16] = {}; for (int i = 1; i < 15; i++) off[i + 1] = off[i] + count[i]; for (int i = 0; i < m; i++) if (len[i]) sym[off[len[i]]++] = u16(i); } };
  auto read = [&](const Code& c) { int code = 0, first = 0, index = 0; for (int l = 1; l < 16; l++) { code |= int(bits(1)); int k = c.count[l]; if (code - k < first) return int(c.sym[index + code - first]); index += k; first = (first + k) << 1; code <<= 1; } broken_file("bad code"); };
  static const int lb[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}, le[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
  static const int db[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}, de[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
  for (bool last = false; !last;) { last = bits(1); u32 type = bits(2); Code L, D;
    if (type == 0) { bb = 0; at -= nb / 8; nb = 0; size_t l = s[at] | s[at + 1] << 8; at += 4; out.insert(out.end(), s + at, s + at + l); at += l; continue; }
    u8 len[320] = {}; if (type == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; L.make(len, 288); for (int i = 0; i < 30; i++) len[i] = 5; D.make(len, 30); }
    else { int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; static const int o[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15}; for (int i = 0; i < nc; i++) len[o[i]] = u8(bits(3)); Code C; C.make(len, 19); u8 l2[320] = {}; for (int i = 0; i < nl + nd;) { int y = read(C); if (y < 16) l2[i++] = u8(y); else { u8 p = y == 16 ? l2[i - 1] : 0; int r = y == 16 ? 3 + bits(2) : y == 17 ? 3 + bits(3) : 11 + bits(7); while (r--) l2[i++] = p; } } L.make(l2, nl); D.make(l2 + nl, nd); }
    for (;;) { int y = read(L); if (y < 256) out.push_back(u8(y)); else if (y == 256) break; else { y -= 257; int l = lb[y] + bits(le[y]), d = read(D); size_t from = out.size() - (db[d] + bits(de[d])); while (l--) out.push_back(out[from++]); } } }
  if (out.size() != want) broken_file("wrong length"); return out; }

struct Entry { const u8* at; u32 z, raw, dim[4]; };
static std::map<string, Entry>& entries() { static std::map<string, Entry> m = [] { std::map<string, Entry> m; const u8* p = people_dat; if (memcmp(p, "PPL1", 4)) broken_file("not the file I know"); u32 n; memcpy(&n, p + 4, 4); p += 8; for (u32 i = 0; i < n; i++) { u16 l; memcpy(&l, p, 2); string name((const char*)p + 2, l); p += 2 + l; u32 h[7]; memcpy(h, p, 28); p += 28; m[name] = {people_dat + h[0], h[1], h[2], {h[3], h[4], h[5], h[6]}}; } return m; }(); return m; }
static vector<u8> raw(const string& n) { auto it = entries().find(n); if (it == entries().end()) broken_file(("no " + n).c_str()); return inflate(it->second.at, it->second.z, it->second.raw); }
template <class T> static vector<T> table(const string& n) { auto b = raw(n); vector<T> v(b.size() / sizeof(T)); memcpy(v.data(), b.data(), v.size() * sizeof(T)); return v; }
static vector<string> lines(const string& n) { auto b = raw(n); vector<string> o; std::stringstream s(string(b.begin(), b.end())); string l; while (std::getline(s, l)) o.push_back(l); return o; }

const Stock& stock() { static const Stock S = [] { Stock s; s.v = table<V>("v"); s.vt = table<V2>("vt"); for (V& p : s.v) p *= .1f;
    auto quads = [](const string& n) { auto a = table<u16>(n); vector<std::array<int, 4>> o(a.size() / 4); for (size_t i = 0; i < a.size(); i++) o[i / 4][i % 4] = a[i]; return o; }; s.f = quads("f"); s.ft = quads("ft"); s.g = raw("g"); s.groups = lines("groups"); s.units = lines("units");
    for (auto& l : lines("bones")) { std::stringstream q(l); Stock::Bone b; string h, t; q >> b.name >> b.parent >> h >> t; auto ids = [](const string& a) { vector<int> o; std::stringstream q(a); string x; while (std::getline(q, x, ',')) o.push_back(atoi(x.c_str())); return o; }; b.head = ids(h); b.tail = ids(t); s.bones.push_back(b); }
    auto wi = raw("wi"); auto ww = table<u16>("ww"); s.wi.resize(s.v.size()); s.ww.resize(s.v.size()); for (size_t i = 0; i < wi.size(); i++) s.wi[i / 8][i % 8] = wi[i], s.ww[i / 8][i % 8] = ww[i] / 65535.f;
    for (u8 b : raw("unit_bones")) s.unitBone.push_back(b); auto t = table<int16_t>("unit_turns"); size_t nb = s.unitBone.size(); s.unit.resize(s.units.size()); for (size_t u = 0; u < s.unit.size(); u++) for (size_t k = 0; k < nb; k++) { const int16_t* q = &t[(u * nb + k) * 4]; s.unit[u].push_back(qnorm({float(q[0]), float(q[1]), float(q[2]), float(q[3])})); } return s; }(); return S; }
static int find(const vector<string>& v, const string& n, const char* what) { for (size_t i = 0; i < v.size(); i++) if (v[i] == n) return int(i); fprintf(stderr, "people: no %s called %s\n", what, n.c_str()); exit(2); }
int Stock::group(const string& n) const { return find(groups, n, "group"); } int Stock::unitOf(const string& n) const { return find(units, n, "facial unit"); }
int Stock::bone(const string& n) const { for (size_t i = 0; i < bones.size(); i++) if (bones[i].name == n) return int(i); fprintf(stderr, "people: no bone called %s\n", n.c_str()); exit(2); }
bool Stock::has(const string& n) const { return entries().count(n); }
static std::mutex gate;
const Stock::Shape* Stock::shape(const string& n) const { static std::map<string, Shape> kept; std::lock_guard<std::mutex> l(gate); auto k = kept.find(n); if (k != kept.end()) return &k->second; auto it = entries().find("t/" + n); if (it == entries().end()) return nullptr;
  auto b = raw("t/" + n); float s; u32 c; memcpy(&s, &b[0], 4); memcpy(&c, &b[4], 4); Shape& o = kept[n]; o.i.resize(c); o.d.resize(c); int at = 0; for (u32 i = 0; i < c; i++) { u16 d; memcpy(&d, &b[8 + 2 * i], 2); at = (at + d) & 0xffff; o.i[i] = at; } const u8* q = &b[8 + 2 * size_t(c)]; bool wide = it->second.dim[1];
  for (int a = 0; a < 3; a++) { int x = 0; for (u32 i = 0; i < c; i++) { size_t k = size_t(a) * c + i; if (wide) x = int16_t(x + (q[k] | q[size_t(3) * c + k] << 8)); else x = int8_t(x + int8_t(q[k])); o.d[i][a] = x * s * .1f; } } return &o; }
vector<string> Stock::shapes() const { vector<string> o; for (auto& e : entries()) if (e.first.compare(0, 2, "t/") == 0) o.push_back(e.first.substr(2)); return o; }

Img<V> Stock::picture(const string& n) const { auto it = entries().find("i/" + n); if (it == entries().end()) return {}; auto b = raw("i/" + n); int w = int(it->second.dim[0]), h = int(it->second.dim[1]); float q = it->second.dim[2] * .001f; const u8* p = b.data();
  static const int QL[64] = {16,11,10,16,24,40,51,61,12,12,14,19,26,58,60,55,14,13,16,24,40,57,69,56,14,17,22,29,51,87,80,62,18,22,37,56,68,109,103,77,24,35,55,64,81,104,113,92,49,64,78,87,103,121,120,101,72,92,95,98,112,100,103,99};
  static const vector<int> ZZ = [] { vector<int> z(64); for (int i = 0; i < 64; i++) z[i] = i; auto key = [](int k) { int s = k / 8 + k % 8; return s * 8 + (s % 2 == 0 ? k % 8 : k / 8); }; std::sort(z.begin(), z.end(), [&](int a, int b) { return key(a) < key(b); }); return z; }();
  float C[8][8]; for (int k = 0; k < 8; k++) for (int x = 0; x < 8; x++) C[k][x] = cosf((2 * x + 1) * k * PI / 16) * (k ? .5f : .35355339f);
  auto plane = [&](int W, int H, float q) { int bw = (W + 7) / 8, bh = (H + 7) / 8, nb = bw * bh; Img<float> o(bw * 8, bh * 8); vector<int> dc(nb); int16_t x = 0; for (int i = 0; i < nb; i++) { x = int16_t(x + (p[2 * i] | p[2 * i + 1] << 8)); dc[i] = x; } const int8_t* ac = (const int8_t*)p + 2 * nb;
    pfor(nb, 64, [&](int i) { float c[64], t[64]; for (int k = 0; k < 64; k++) c[ZZ[k]] = (k ? float(ac[size_t(k - 1) * nb + i]) : float(dc[i])) * max(1.f, QL[ZZ[k]] * q); for (int r = 0; r < 8; r++) for (int x = 0; x < 8; x++) { float s = 0; for (int k = 0; k < 8; k++) s += c[r * 8 + k] * C[k][x]; t[r * 8 + x] = s; } for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { float s = 0; for (int k = 0; k < 8; k++) s += t[k * 8 + x] * C[k][y]; o.at(i % bw * 8 + x, i / bw * 8 + y) = s + 128; } }); p += size_t(nb) * 65; return o; };
  auto Y = plane(w, h, q), B = plane((w + 1) / 2, (h + 1) / 2, q * 1.3f), R = plane((w + 1) / 2, (h + 1) / 2, q * 1.3f); Img<V> o(w, h); pfor(h, 16, [&](int y) { for (int x = 0; x < w; x++) { float l = Y.at(x, y), cb = B.bil(x * .5f + .25f, y * .5f + .25f) - 128, cr = R.bil(x * .5f + .25f, y * .5f + .25f) - 128; V c(l + 1.402f * cr, l - .344136f * cb - .714136f * cr, l + 1.772f * cb); o.at(x, y) = vmax(V(0), vmin(V(1), c / 255.f)); } }); return o; }
const Stock::Garment* Stock::garment(const string&) const { return nullptr; }
