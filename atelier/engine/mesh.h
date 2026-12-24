// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// mesh.h - triangle meshes and the shape tools. Metres, y up. Every tool returns a closed Mesh unless it says otherwise.
#pragma once
#include "core.h"
struct SH { V c[4]; }; // light at a point: mean, then its x, y, z slope
struct I3 { int a, b, c; };
struct Box { V lo{1e30f}, hi{-1e30f}; void add(V p) { lo = vmin(lo, p); hi = vmax(hi, p); } void add(const Box& b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); }
  float area() const { V d = hi - lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; } V mid() const { return (lo + hi) * .5f; }
  bool has(V p, float g = 0) const { return p.x > lo.x - g && p.y > lo.y - g && p.z > lo.z - g && p.x < hi.x + g && p.y < hi.y + g && p.z < hi.z + g; } };
struct Colour : V { Colour(int h) : V(hex(u32(h))) {} Colour(V v) : V(v) {} }; // 0xRRGGBB, or a linear V
struct Mat { int id = 0; // a material; see material.h
  Mat coloured(Colour c) const; Mat rough(float r) const; Mat worn(float w) const; Mat sized(float k) const; Mat relief(float k) const; Mat look(std::function<void(struct Surf&, float)> f) const; Mat dusty(Colour c) const; };
struct Mesh {
  vector<V> p, q /*positions at shutter close, optional*/, n, col, ref /*where the texture sits, optional*/; vector<V2> uv; vector<float> edge /*1 sharp outer edge, -1 hollow*/;
  vector<I3> f; vector<int> fm /*material per face*/; vector<SH> sh; int mat = 0; bool twoside = false; float grain = 0; // grain: longest edge allowed for stored light, 0 = the scene decides
  int add(V a) { p.push_back(a); return int(p.size()) - 1; }
  void tri(int a, int b, int c, int m = -1) { f.push_back({a, b, c}); if (m >= 0 || fm.size()) { fm.resize(f.size(), mat); fm.back() = m >= 0 ? m : mat; } }
  void quad(int a, int b, int c, int d, int m = -1) { tri(a, b, c, m); tri(a, c, d, m); }
  void normals();                                                     // smooth normals everywhere
  void append(const Mesh& m);
  void move(X x, float s = 1) { if (ref.empty()) ref = p; for (auto& v : p) v = x.at(v * s); for (auto& v : n) v = x.dir(v); }
  Mesh to(X x) const { Mesh m = *this; m.move(x); return m; }         // a copy at another place; the texture goes with it
  Mesh to(V p) const { return to(X{Q(), p}); }
  Mesh to(std::initializer_list<float> p) const { return to(V(p.begin()[0], p.begin()[1], p.begin()[2])); } // to({x, y, z})
  Mesh of(Mat m) const { Mesh k = *this; k.mat = m.id; k.fm.clear(); return k; }
  Mesh tinted(Colour c) const { Mesh k = *this; if (k.col.empty()) k.col.assign(p.size(), V(1)); for (V& v : k.col) v *= c; return k; }
  Mesh shifted(V d) const { Mesh k = *this; if (k.ref.empty()) k.ref = k.p; for (V& v : k.ref) v += d; return k; } // other part of the texture
  Mesh here() const { Mesh k = *this; k.ref = k.p; return k; }        // the texture belongs to the place: walls and floors made of several pieces
  Mesh flipped() const { Mesh k = *this; for (auto& t : k.f) std::swap(t.b, t.c); for (V& v : k.n) v = -v; return k; } // a ceiling out of a field
  Mesh fine(float g) const { Mesh k = *this; k.grain = g; return k; }
  Box bounds() const { Box b; for (V v : p) b.add(v); return b; } };
inline Mesh operator+(Mesh a, const Mesh& b) { if (a.p.empty()) return b; a.append(b); return a; }
inline Mesh& operator+=(Mesh& a, const Mesh& b) { if (a.p.empty()) a = b; else a.append(b); return a; }
typedef vector<V2> Outline; // points round a flat shape, against the clock

void finish(Mesh& m, float angle = 35, const vector<V>* flat = nullptr);            // sharp edges where faces meet at more than angle degrees, normals, worn-edge numbers
void refine(Mesh& m, float longest);               // splits long edges, no gaps
vector<I3> fill(const vector<V2>& p, const vector<vector<int>>& loops); // triangles inside closed loops (outer ones and holes, any order)

Mesh box(V size, float bevel = 0);                 // centred
Mesh rough_box(V size, float rough, int seed);     // a brick or rubble stone: rounded, dented
Mesh cylinder(float r, float h, float bevel = 0, int n = 48);  // along y, centred
Mesh ball(V radii, int n = 48);
Mesh lathe(const vector<V2>& profile, int n = 64); // profile: (radius, y) from bottom to top
Mesh extrude(const Outline& o, float depth, float bevel = 0, const vector<Outline>& holes = {}); // along z, centred
Mesh sweep(const vector<V>& path, float r0, float r1 = -1, int n = 12); // round bar along a line
Mesh sweep(const vector<V>& path, const Outline& section, V up = V(0, 1, 0)); // any section; section x to the side, y towards up
Mesh field(float w, float d, float cell, const std::function<float(float, float)>& height); // open sheet, y = height(x, z), centred
Mesh sheet(V corner, V eu, V ev, const std::function<bool(V)>& hole = nullptr, float cell = 0); // open flat sheet facing cross(eu, ev); cell: grid on which the hole is cut, 0 = .1
Mesh repeat(const Mesh& m, int n, const std::function<X(int)>& place);
Outline circle(float r, int n = 48, V2 c = {0, 0}); Outline rect(float w, float h, V2 c = {0, 0});
Outline smooth(const Outline& points, int per = 5); // round line through the points of a profile; a point given twice stays a corner
vector<V> curve(const vector<V>& points, int per = 8, bool closed = false); // smooth line through points
