// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// break.h - closed meshes cut into rough matching pieces, bodies that fall, touch, split and come to rest, and flying chips.
#pragma once
#include "mesh.h"
#include <map>
#include <set>
struct World; struct Blas;
struct Cracks { int n = 60 /*pieces*/; float rough = .02f /*metres the cracks wander*/; V near{1e9f}; float focus = 1 /*pieces near this point are so many times smaller*/, reach = .5f; int seed = 1; V flat{1} /*2 = pieces half as long along this axis, 0 = cut right through*/; float chip = -1 /*metres that flake off the edges once a crack opens; -1 = rough / 6*/;
  Cracks& cut_through(V f) { flat = f; return *this; }
  Cracks& chipped(float c) { chip = c; return *this; }
  Cracks& at(V p, float times, float r) { near = p; focus = times; reach = r; return *this; } };
struct Part { Mesh m, worn /*with flaked edges, shown once the crack is open*/; V com; float vol = 0; int body = -1; float gap = 0; V push; std::shared_ptr<Blas> b, bw; };
struct Body { vector<int> parts; V com, half; float mass = 1, r = 0; float I[9] = {}; X x; V v, w; vector<V> pts, pn; vector<float> pd; vector<std::pair<V, V>> edges /*of the body bounded by the planes pn, pd*/; bool on = false, asleep = false; float slow = 0, moved = 0; };
struct Rubble { vector<Part> part; vector<Body> body; float strength = 1.6f /*speed of a hit that splits a body into its parts*/, density = 2000, dusty = 1, grip = .6f; int fixed = -1; V colour, dust; std::set<std::pair<int, int>> joined;
  void group(const vector<V>& centres, const std::function<bool(V)>& falls = nullptr); // parts nearest to a centre form one body; where falls() is false they stay for ever
  void remove(const std::function<bool(V)>& gone);      // parts that are missing from the start
  void open(V c, float radius, float gap = .004f);      // cracks are seen up to this distance
  void let_go(int body, V speed = V(), V spin = V());   // from now on it falls
  void drive(int body, V speed);                        // call in every step: it is moved at this speed, whatever its weight (a rope, a hand)
  int size() const { return int(body.size()); } V place(int b) const { return body[b].x.p; } int nearest(V p) const; bool loose(int b) const { return body[b].on; }
  std::function<V(V)> bend; // set in at(): moves everything that has not been let go; every piece stays stiff, so that cracks open where it bends
  X bent(V c) const;                                    // the place and turn that bend() gives to a stiff piece at c
  X pose(const Part& p, float ahead) const; float away(const Part& p) const;   // inner
  void make_body(Body& b); void split(int b); };
vector<Mesh> fracture(const Mesh& closed, const Cracks& c, int outside, int inside); // inside faces get the second material
Mesh flake(const Mesh& piece, float chip); // the same piece with flaked edges
struct Hits { std::function<void(V place, float speed, float mass, Rubble& r)> hit; };
void fall(vector<Rubble*>& all, const World& still, float dt, const Hits& h);
struct Chip { V p, v, axis; float size, turn; V col; bool rest; };
struct Chips { vector<Chip> c; void step(float dt, const World& still, Rng& r); Mesh mesh(float dt, int mat) const; };
