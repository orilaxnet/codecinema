// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// clay.h - sculpting: round cones, ellipsoids, blocks and any distance you write, melted together, cut, displaced, then meshed (surface nets).
#pragma once
#include "mesh.h"
struct Lump { int type /*0 cone, 1 ellipsoid, 2 block, 3 own*/; V a, b; float ra, rb; Q q; V r; float k; bool cut; V col; int tag; std::function<float(V)> own; };
inline float smin(float a, float b, float k) { float h = max(k - fabsf(a - b), 0.f) / k; return min(a, b) - h * h * k * .25f; }
struct Clay { vector<Lump> L; X frame; float scale = 1; V col{1}; float k = .02f; int tag = 0; // current modelling frame, colour, blend width
  std::function<float(V, float, int)> skin; // extra displacement (point, distance, tag)
  std::function<V(V, V, int)> paint;        // final colour (point, colour, tag)
  Clay& cone(V a, float ra, V b, float rb, float kk = -1, bool cut = false) { L.push_back({0, frame.at(a * scale), frame.at(b * scale), ra * scale, rb * scale, Q(), V(), (kk < 0 ? k : kk) * scale + 1e-5f, cut, col, tag}); return *this; }
  Clay& ball(V c, V r, float kk = -1, bool cut = false, Q q = Q()) { L.push_back({1, frame.at(c * scale), V(), 0, 0, frame.q * q, r * scale, (kk < 0 ? k : kk) * scale + 1e-5f, cut, col, tag}); return *this; }
  Clay& block(V c, V half, float round = .01f, float kk = -1, bool cut = false, Q q = Q()) { ball(c, half, kk, cut, q); L.back().type = 2; L.back().ra = round * scale; return *this; }
  Clay& shape(V c, float reach, std::function<float(V)> distance, float kk = -1, bool cut = false) { ball(c, V(reach), kk, cut); L.back().type = 3; L.back().own = distance; return *this; } // distance in world metres, never too long; inside a ball of size reach
  Clay& chain(const vector<V>& p, float r0, float r1, float kk = -1) { for (size_t i = 0; i + 1 < p.size(); i++) { float t = float(i) / (p.size() - 1), u = float(i + 1) / (p.size() - 1); cone(p[i], mix(r0, r1, t), p[i + 1], mix(r0, r1, u), kk); } return *this; }
  static float dist(const Lump& l, V p) { if (l.type == 0) { V pa = p - l.a, ba = l.b - l.a; float h = clampf(dot(pa, ba) / (dot(ba, ba) + 1e-12f)); return len(pa - ba * h) - mix(l.ra, l.rb, h); } if (l.type == 3) return max(l.own(p), len(p - l.a) - l.r.x); V q = rot(conj(l.q), p - l.a); if (l.type == 2) { V d(fabsf(q.x) - l.r.x + l.ra, fabsf(q.y) - l.r.y + l.ra, fabsf(q.z) - l.r.z + l.ra); return len(vmax(d, V(0))) + min(0.f, max(d.x, max(d.y, d.z))) - l.ra; } V u = q / l.r; float k0 = len(u), k1 = len(u / l.r); return k0 < 1e-6f ? -min(l.r.x, min(l.r.y, l.r.z)) : k0 * (k0 - 1) / k1; }
  float eval(V p, const vector<int>& use, V* c = nullptr, int* tg = nullptr) const { float d = 1e3f; V C(1); int T = 0; float bw = 1e9f; for (int i : use) { const Lump& l = L[i]; float e = dist(l, p); if (l.cut) { d = -smin(-d, e, l.k); bw = max(bw, -e); continue; } if (c) { float w = l.tag == T ? clampf(.5f + .5f * (d - e) / l.k) : e < bw ? 1.f : 0.f; C = mix(C, l.col, w); if (e < bw) bw = e, T = l.tag; } else if (e < bw) bw = e, T = l.tag; d = smin(d, e, l.k); } if (skin) d += skin(p, d, T); if (c) *c = C; if (tg) *tg = T; return d; }
  Mesh mesh(float h) const; }; // h: size of the grid in metres
