// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// dice.h - chance that knows what it threw before: the rays of one pixel spread evenly over lamp, lens, shutter and pixel. Used by the new drawing (fresh.cpp) in place of Rng.
// Sobol's sequence in four dimensions, scrambled anew for every use, pixel and frame (Owen's scrambling by a hash: S. Laine and T. Karras 2011, B. Burley 2020). Idea and test: OpenQMC, see cloud/engine/REPORT.md.
#pragma once
#include "core.h"
struct Dice { u32 pixel = 0, i = 0, key = 0; int left = 0; float v[4];
  static u32 stir(u32 a, u32 b) { u32 h = (a ^ b * 0x9E3779B1u) * 0x85EBCA6Bu; h ^= h >> 15; h = (h + b) * 0xC2B2AE35u; return h ^ h >> 16; }
  static u32 turn(u32 x) { x = __builtin_bswap32(x); x = (x >> 4 & 0x0F0F0F0Fu) | (x & 0x0F0F0F0Fu) << 4; x = (x >> 2 & 0x33333333u) | (x & 0x33333333u) << 2; return (x >> 1 & 0x55555555u) | (x & 0x55555555u) << 1; }
  static u32 owen(u32 x, u32 s) { x ^= x * 0x3D20ADEAu; x += s; x *= s >> 16 | 1; x ^= x * 0x05526C56u; x ^= x * 0x53A22864u; return x; } // on bits in turned order
  static const int B = 10; // 1024 rays before a new scrambling begins
  struct Table { alignas(16) u32 t[1 << B][4]; Table() { u32 m[4][B]; const int deg[4] = {0, 1, 2, 3}, poly[4] = {0, 0, 1, 1}, first[4][3] = {{1}, {1}, {1, 3}, {1, 3, 1}}; for (int d = 0; d < 4; d++) for (int k = 0; k < B; k++) { u32 q; if (d == 0) q = 1; else if (k < deg[d]) q = first[d][k]; else { int s = deg[d]; q = m[d][k - s] ^ m[d][k - s] << s; for (int j = 1; j < s; j++) if (poly[d] >> (s - 1 - j) & 1) q ^= m[d][k - j] << j; } m[d][k] = q; }
      for (u32 n = 0; n < 1u << B; n++) for (int d = 0; d < 4; d++) { u32 x = 0; for (int k = 0; k < B; k++) if (n >> k & 1) x ^= m[d][k] << (31 - k); t[n][d] = turn(x); } } };
  static const Table& table() { static const Table T; return T; } const Table* T = &table();
  Dice(u64 a = 0, u64 b = 0) { start(int(a & 0xFFFF), int(a >> 16), int(b), 0); }
  void start(int x, int y, int frame, int n) { pixel = stir(stir(stir(u32(x), 0x51u), u32(y)), u32(frame) * 1031u + u32(n >> B)); i = u32(n) & ((1u << B) - 1); key = 0; left = 0; } // the n-th ray of a pixel
  // where in the pixel and when in the shutter the n-th ray goes: the same in every frame, or still edges would flicker
  void place(int x, int y, int n, float& a, float& b, float& tm) { start(x, y, -1, n); four(); a = v[0]; b = v[1]; tm = v[2]; left = 0; }
  void at(int k) { key = 64 + k; left = 0; } // this use of chance has its own numbers, whatever was asked before it
  static __m128i turn4(__m128i x) { const __m128i lo = _mm_set1_epi8(15), T0 = _mm_setr_epi8(0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15); x = _mm_shuffle_epi8(x, _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)); return _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(T0, _mm_and_si128(x, lo)), 4), _mm_shuffle_epi8(T0, _mm_and_si128(_mm_srli_epi16(x, 4), lo))); }
  // four numbers at once: the n-th point of the sequence, each of its coordinates scrambled by a seed of its own
  void four() { const u32 s = stir(pixel, key++); auto M = [](__m128i a, __m128i b) { return _mm_mullo_epi32(a, b); }; auto K = [](u32 k) { return _mm_set1_epi32(int(k)); }; __m128i x = _mm_load_si128((const __m128i*)T->t[turn(owen(turn(i), s)) & ((1u << B) - 1)]);
    __m128i h = M(_mm_xor_si128(K(s), _mm_setr_epi32(0x1B873593, 0x3C6EF372, int(0xDAA66D2Bu), 0x78DDE6E4)), K(0x85EBCA6Bu)); h = _mm_xor_si128(h, _mm_srli_epi32(h, 15)); h = M(h, K(0xC2B2AE35u)); h = _mm_xor_si128(h, _mm_srli_epi32(h, 16));
    x = _mm_xor_si128(x, M(x, K(0x3D20ADEAu))); x = _mm_add_epi32(x, h); x = M(x, _mm_or_si128(_mm_srli_epi32(h, 16), K(1))); x = _mm_xor_si128(x, M(x, K(0x05526C56u))); x = _mm_xor_si128(x, M(x, K(0x53A22864u))); _mm_storeu_ps(v, _mm_mul_ps(_mm_cvtepi32_ps(_mm_srli_epi32(turn4(x), 8)), _mm_set1_ps(1.f / 16777216.f))); }
  float f() { if (!left) four(), left = 4; return v[4 - left--]; } float f(float a, float b) { return a + (b - a) * f(); }
  static float wave(float t) { t -= floorf(t + .5f); float x = t * (8 - 16 * fabsf(t)); return x * (.775f + .225f * fabsf(x)); } // sine of t turns, to .001
  V ball() { four(); left = 0; float z = 1 - 2 * v[0], r = sqrtf(max(0.f, 1 - z * z)), q = v[2]; u32 b; memcpy(&b, &q, 4); b = b / 3 + 709921077; float k; memcpy(&k, &b, 4); k = k - (k * k * k - q) / (3 * k * k); k = min(k, 1.f); /* cube root */ return V(wave(v[1] + .25f) * r, wave(v[1]) * r, z) * k; } };
