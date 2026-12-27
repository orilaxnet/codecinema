// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// core.h - maths, noise, random numbers, threads, images. Knows nothing about any scene.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <immintrin.h>
using std::vector; using std::string; using std::min; using std::max;
typedef uint32_t u32; typedef uint8_t u8; typedef uint64_t u64;
const float PI = 3.14159265f;
struct V2 { float x = 0, y = 0; };
struct V { float x = 0, y = 0, z = 0; V() {} V(float a) : x(a), y(a), z(a) {} V(float a, float b, float c) : x(a), y(b), z(c) {}
  float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V operator/(V a, V b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V operator*(float s, V a) { return a * s; }
inline V operator/(V a, float s) { return a * (1.f / s); }
inline V operator-(V a) { return {-a.x, -a.y, -a.z}; }
inline V& operator+=(V& a, V b) { a = a + b; return a; }
inline V& operator-=(V& a, V b) { a = a - b; return a; }
inline V& operator*=(V& a, V b) { a = a * b; return a; }
inline V& operator*=(V& a, float b) { a = a * b; return a; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V a) { return sqrtf(dot(a, a)); }
inline V norm(V a) { return a * (1.f / sqrtf(dot(a, a) + 1e-20f)); }
inline V vmin(V a, V b) { return {min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)}; }
inline V vmax(V a, V b) { return {max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)}; }
inline float clampf(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline V mix(V a, V b, float t) { return a + (b - a) * t; }
inline float sstep(float a, float b, float x) { x = clampf((x - a) / (b - a)); return x * x * (3 - 2 * x); }
inline float lum(V c) { return .2126f * c.x + .7152f * c.y + .0722f * c.z; }
inline float sq(float x) { return x * x; }
inline V hex(u32 h) { auto f = [](u32 v) { float c = (v & 255) / 255.f; return powf(c, 2.2f); }; return {f(h >> 16), f(h >> 8), f(h)}; } // sRGB -> linear
inline void basis(V n, V& t, V& b) { float s = n.z >= 0 ? 1.f : -1.f, a = -1.f / (s + n.z), c = n.x * n.y * a; t = {1 + s * n.x * n.x * a, s * c, -s * n.x}; b = {c, s + n.y * n.y * a, -n.y}; }

struct Q { float w = 1, x = 0, y = 0, z = 0; };                       // rotation
inline Q operator*(Q a, Q b) { return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w}; }
inline Q qaxis(V a, float r) { a = norm(a); float s = sinf(r / 2); return {cosf(r / 2), a.x * s, a.y * s, a.z * s}; }
inline Q qnorm(Q q) { float l = 1.f / sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); return {q.w * l, q.x * l, q.y * l, q.z * l}; }
inline Q conj(Q q) { return {q.w, -q.x, -q.y, -q.z}; }
inline V rot(Q q, V v) { V u(q.x, q.y, q.z); V t = cross(u, v) * 2.f; return v + t * q.w + cross(u, t); }
inline Q qmix(Q a, Q b, float t) { float s = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0 ? -1.f : 1.f; return qnorm({mix(a.w, s * b.w, t), mix(a.x, s * b.x, t), mix(a.y, s * b.y, t), mix(a.z, s * b.z, t)}); }
inline Q qfromto(V a, V b) { a = norm(a); b = norm(b); V c = cross(a, b); float d = dot(a, b); if (d < -.9999f) { V t, u; basis(a, t, u); return {0, t.x, t.y, t.z}; } return qnorm({1 + d, c.x, c.y, c.z}); }
struct X { Q q; V p; V at(V v) const { return rot(q, v) + p; } V dir(V v) const { return rot(q, v); } V inv(V v) const { return rot(conj(q), v - p); } };
inline X operator*(X a, X b) { return {a.q * b.q, a.at(b.p)}; }

// place p, local y along y, local z as near to z as possible
inline X aim(V p, V y, V z) { y = norm(y); V x = norm(cross(y, z)); z = cross(x, y); float t = x.x + y.y + z.z; Q q; if (t > 0) { float s = sqrtf(t + 1) * 2; q = {s / 4, (y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s}; } else if (x.x > y.y && x.x > z.z) { float s = sqrtf(1 + x.x - y.y - z.z) * 2; q = {(y.z - z.y) / s, s / 4, (y.x + x.y) / s, (z.x + x.z) / s}; } else if (y.y > z.z) { float s = sqrtf(1 + y.y - x.x - z.z) * 2; q = {(z.x - x.z) / s, (y.x + x.y) / s, s / 4, (z.y + y.z) / s}; } else { float s = sqrtf(1 + z.z - x.x - y.y) * 2; q = {(x.y - y.x) / s, (z.x + x.z) / s, (z.y + y.z) / s, s / 4}; } return {qnorm(q), p}; }
struct Rng { u64 s; Rng(u64 a = 1, u64 b = 0) { s = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full + 0x165667B19E3779F9ull); next(); next(); }
  u32 next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return u32((s * 0x2545F4914F6CDD1Dull) >> 32); }
  float f() { return (next() >> 8) * (1.f / 16777216.f); } float f(float a, float b) { return a + (b - a) * f(); }
  V ball() { V p; do p = {f(-1, 1), f(-1, 1), f(-1, 1)}; while (dot(p, p) > 1); return p; } };
inline u32 hash3(int x, int y, int z) { u32 h = u32(x) * 73856093u ^ u32(y) * 19349663u ^ u32(z) * 83492791u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; h *= 0x27d4eb2du; return h ^ (h >> 16); }
inline float h01(int x, int y, int z = 0) { return (hash3(x, y, z) >> 8) * (1.f / 16777216.f); }
// value noise in 0..1; per > 0 makes it repeat every per cells
inline float noise(V p, int per = 0) {
  float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z); int i = int(fx), j = int(fy), k = int(fz);
  float u = p.x - fx, v = p.y - fy, w = p.z - fz; u = u * u * u * (u * (u * 6 - 15) + 10); v = v * v * v * (v * (v * 6 - 15) + 10); w = w * w * w * (w * (w * 6 - 15) + 10);
  auto H = [&](int a, int b, int c) { a += i; b += j; c += k; if (per) { a = ((a % per) + per) % per; b = ((b % per) + per) % per; } return h01(a, b, c); };
  return mix(mix(mix(H(0,0,0), H(1,0,0), u), mix(H(0,1,0), H(1,1,0), u), v), mix(mix(H(0,0,1), H(1,0,1), u), mix(H(0,1,1), H(1,1,1), u), v), w); }
inline float fbm(V p, int oct = 5, float gain = .5f, int per = 0) { float s = 0, a = 1, t = 0; for (int i = 0; i < oct; i++) { s += a * noise(p, per); t += a; a *= gain; p = p * 2.f + V(per ? 0 : 1.7f, per ? 0 : 9.2f, 3.1f); if (per) per *= 2; } return s / t; }
inline V noise3(V p) { return {noise(p) * 2 - 1, noise(p + V(31.4f, 7.7f, 2.2f)) * 2 - 1, noise(p + V(5.1f, 47.3f, 19.9f)) * 2 - 1}; }
// distance to nearest and second nearest feature point in 2D (cells, cracks)
inline V2 cells(float x, float y, int seed, int per = 0) { int i = int(floorf(x)), j = int(floorf(y)); float a = 9, b = 9; for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { int ci = i + di, cj = j + dj, hi = ci, hj = cj; if (per) { hi = ((ci % per) + per) % per; hj = ((cj % per) + per) % per; } float px = ci + h01(hi, hj, seed), py = cj + h01(hi, hj, seed + 77); float d = sq(px - x) + sq(py - y); if (d < a) { b = a; a = d; } else if (d < b) b = d; } return {sqrtf(a), sqrtf(b)}; }

inline int nthreads() { static int n = [] { const char* e = getenv("THREADS"); return e ? atoi(e) : 3; }(); return n; }
__attribute__((noinline)) inline int& my_threads() { static thread_local int n = nthreads(); return n; } // how many this thread may use
template <class F> void pfor(int n, int grain, F f) { // f(i) for i in 0..n
  std::atomic<int> next{0}; auto work = [&] { for (;;) { int a = next.fetch_add(grain); if (a >= n) return; for (int i = a, e = min(n, a + grain); i < e; i++) f(i); } };
  const int have = my_threads(), W = max(1, min(have, (n + grain - 1) / grain)), each = max(1, have / W); // a loop inside a loop shares the threads of the outer one
  vector<std::thread> t; for (int i = 1; i < W; i++) t.emplace_back([&] { my_threads() = each; work(); }); my_threads() = each; work(); my_threads() = have; for (auto& x : t) x.join(); }
inline double now() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

template <class T> struct Img { int w = 0, h = 0; vector<T> d; Img() {} Img(int a, int b, T v = T()) : w(a), h(b), d(size_t(a) * b, v) {}
  T& at(int x, int y) { return d[size_t(y) * w + x]; } const T& at(int x, int y) const { return d[size_t(y) * w + x]; }
  const T& cl(int x, int y) const { return at(x < 0 ? 0 : x >= w ? w - 1 : x, y < 0 ? 0 : y >= h ? h - 1 : y); }
  T bil(float x, float y) const { x -= .5f; y -= .5f; int i = int(floorf(x)), j = int(floorf(y)); float u = x - i, v = y - j; return (cl(i, j) * (1 - u) + cl(i + 1, j) * u) * (1 - v) + (cl(i, j + 1) * (1 - u) + cl(i + 1, j + 1) * u) * v; } };
template <class T> void blur(Img<T>& a, float sigma) { int r = max(1, int(sigma * 2.5f)); vector<float> k(r + 1); float s = 0; for (int i = 0; i <= r; i++) { k[i] = expf(-.5f * sq(i / sigma)); s += i ? 2 * k[i] : k[i]; } for (auto& x : k) x /= s;
  Img<T> b(a.w, a.h); pfor(a.h, 8, [&](int y) { for (int x = 0; x < a.w; x++) { T v = a.at(x, y) * k[0]; for (int i = 1; i <= r; i++) v = v + (a.cl(x - i, y) + a.cl(x + i, y)) * k[i]; b.at(x, y) = v; } });
  pfor(a.h, 8, [&](int y) { for (int x = 0; x < a.w; x++) { T v = b.at(x, y) * k[0]; for (int i = 1; i <= r; i++) v = v + (b.cl(x, y - i) + b.cl(x, y + i)) * k[i]; a.at(x, y) = v; } }); }
struct RGB { u8 r, g, b; };
inline float to_srgb(float c) { c = clampf(c); return c < .0031308f ? 12.92f * c : 1.055f * powf(c, 1 / 2.4f) - .055f; }
// PNG writer with its own small deflate (fixed codes, 'up' filter, hash-chain matches)
inline void write_png(const string& name, const Img<RGB>& im) {
  size_t row = im.w * 3; vector<u8> raw((row + 1) * im.h);
  for (int y = 0; y < im.h; y++) { raw[y * (row + 1)] = 2; const u8 *c = &im.d[size_t(y) * im.w].r, *u = y ? c - row : nullptr; for (size_t i = 0; i < row; i++) raw[y * (row + 1) + 1 + i] = c[i] - (u ? u[i] : 0); }
  vector<u8> z = {0x78, 1}; u64 bb = 0; int nb = 0; auto put = [&](u32 v, int n) { bb |= u64(v) << nb; nb += n; while (nb >= 8) { z.push_back(u8(bb)); bb >>= 8; nb -= 8; } };
  auto rev = [](u32 v, int n) { u32 r = 0; while (n--) { r = r << 1 | (v & 1); v >>= 1; } return r; };
  auto lit = [&](int s) { if (s < 144) put(rev(0x30 + s, 8), 8); else if (s < 256) put(rev(0x190 + s - 144, 9), 9); else if (s < 280) put(rev(s - 256, 7), 7); else put(rev(0xC0 + s - 280, 8), 8); };
  static const int lb[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}, le[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
  static const int db[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}, de[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
  put(1, 1); put(1, 2); vector<int> head(1 << 15, -1); size_t N = raw.size();
  for (size_t i = 0; i < N;) { int best = 0, dist = 0; if (i + 4 < N) { u32 k; memcpy(&k, &raw[i], 4); k = (k * 2654435761u) >> 17; int c = head[k]; head[k] = int(i); if (c >= 0 && i - c < 32768) { int l = 0; while (l < 258 && i + l < N && raw[c + l] == raw[i + l]) l++; if (l >= 4) { best = l; dist = int(i) - c; } } }
    if (best) { int a = 28; while (lb[a] > best) a--; lit(257 + a); put(best - lb[a], le[a]); int b = 29; while (db[b] > dist) b--; put(rev(b, 5), 5); put(dist - db[b], de[b]); i += best; } else lit(raw[i++]); }
  lit(256); put(0, 7); u32 a = 1, b = 0; for (size_t i = 0; i < raw.size();) { for (size_t e = min(raw.size(), i + 5000); i < e; i++) a += raw[i], b += a; a %= 65521; b %= 65521; } u32 ad = b << 16 | a; for (int s = 24; s >= 0; s -= 8) z.push_back(u8(ad >> s));
  static u32 T[256]; if (!T[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[n] = c; }
  FILE* f = fopen(name.c_str(), "wb"); if (!f) { perror(name.c_str()); return; } fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  auto chunk = [&](const char* id, const vector<u8>& d) { u32 n = u32(d.size()), c = ~0u; auto be = [&](u32 v) { u8 q[4] = {u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)}; fwrite(q, 1, 4, f); }; be(n); fwrite(id, 1, 4, f); fwrite(d.data(), 1, n, f); for (int i = 0; i < 4; i++) c = T[(c ^ id[i]) & 255] ^ (c >> 8); for (u8 x : d) c = T[(c ^ x) & 255] ^ (c >> 8); be(~c); };
  vector<u8> h(13); for (int i = 0; i < 4; i++) { h[i] = u8(im.w >> (24 - 8 * i)); h[4 + i] = u8(im.h >> (24 - 8 * i)); } h[8] = 8; h[9] = 2; chunk("IHDR", h); chunk("IDAT", z); chunk("IEND", {}); fclose(f); }
template <class T> bool save_vec(const string& n, const vector<T>& v) { FILE* f = fopen(n.c_str(), "wb"); if (!f) return false; u64 c = v.size(); fwrite(&c, 8, 1, f); fwrite(v.data(), sizeof(T), c, f); fclose(f); return true; }
template <class T> bool load_vec(const string& n, vector<T>& v) { FILE* f = fopen(n.c_str(), "rb"); if (!f) return false; u64 c = 0; bool ok = fread(&c, 8, 1, f) == 1; if (ok) { v.resize(c); ok = fread(v.data(), sizeof(T), c, f) == c; } fclose(f); return ok; }
