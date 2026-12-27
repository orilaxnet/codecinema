// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// scene.h - what a scene is made of, and the film that draws it. This is the file to read; MANUAL.md explains it.
#pragma once
#include "denoise.h"
#include "look.h"
#include "material.h"
#include "break.h"
struct Thing { Mesh mesh; X pose; bool show = true; std::function<V(V)> bend; bool glass = false; std::shared_ptr<Blas> blas; }; // bend: moves every point (sway, wave); set it in at()
struct Line { float t0 = 0, t1 = 0; string text; };  // a spoken sentence
inline X shift(float x, float y, float z) { return {Q(), V(x, y, z)}; } inline X shift(V p) { return {Q(), p}; }
inline X turnX(float a) { return {qaxis({1, 0, 0}, a), V()}; } inline X turnY(float a) { return {qaxis({0, 1, 0}, a), V()}; } inline X turnZ(float a) { return {qaxis({0, 0, 1}, a), V()}; }
inline float prog(float t, float a, float b) { return clampf((t - a) / (b - a)); }   // 0..1 between two moments
inline float ease(float x) { x = clampf(x); return x * x * x * (x * (x * 6 - 15) + 10); }
struct Actor; struct Engine; struct Human; struct Who; struct Outfit;
struct Scene {
  virtual ~Scene(); virtual void build() = 0; virtual void at(float) {} virtual void step(float, float) {}
  // ---- to set in build(); cam, film, air and lamp power also in at()
  Cam cam; FilmLook film; Air air; Sky sky; float subject = 1;  // subject: size in metres of what we look at (person 1, hand .2, building 5)
  float detail = 0;                                             // longest edge that carries stored light; 0 = subject / 10
  int looks = 0;                                                // rays for the stored light of one point; 0 = 100
  void space(V lo, V hi) { room = Box(); room.add(lo); room.add(hi); }   // where things happen: probes, beams of light and dust live in this box
  void still(const Mesh& m); void still(const Mesh& m, Mat a) { still(m.of(a)); }       // never moves; its soft light is traced once
  Thing* moving(const Mesh& m); Thing* moving(const Mesh& m, Mat a) { return moving(m.of(a)); } // pose set in at()
  void scatter(const Mesh& m, const vector<X>& places); void scatter(const Mesh& m, Mat a, const vector<X>& places) { scatter(m.of(a), places); } // one mesh at many places (grass, pebbles, bolts): costs the memory of one
  Rubble* breakable(const Mesh& closed, Mat outside, Mat inside, const Cracks& c);     // one mesh that will break
  Rubble* stones(const vector<Mesh>& each, Mat outside, Mat inside, int parts = 1, float rough = .02f); // many bodies; each may come apart into so many parts
  Lamp* sun(V towards, Colour c = V(13.5f, 11.4f, 8.4f), float soft = .0047f); Lamp* lamp(V p, Colour c, float power, float radius = .02f); // power: brightness at one metre
  void window(V corner, V eu, V ev, V light);                   // a rectangle of sky seen from inside; cross(eu, ev) looks into the room
  void daylight(V towards_sun, float clouds = .3f); void overcast(float bright = 1); void studio(float bright = 1);   // whole settings of light
  void backdrop(Colour c = 0xe9e7e2, float behind = 1.2f);      // for a studio: endless ground at height 0 that bends up `behind` subjects behind the origin
  Human* person(const Who& who, const Outfit& wear); Human* person(const Who& who); // a believable person, see human.h; moved in at()
  // ---- to use in step()
  bool now(float t0) const { return t0 > clock - dt_ && t0 <= clock; }
  void puff(V p, float radius, float amount, V speed = V());    // dust; amount .05 thin .. .6 thick
  void spray(V p, V dir, int n, float speed, float size, const vector<Colour>& colours, float wide = .6f); // chips
  // ---- to use in at(): a name for a place, written with its spot on the picture to OUT/NAME.marks (--list)
  void mark(const string& what, V p) { marks.push_back({what, p}); }
  // ---- times of the narration, given from outside
  const Line& line(int i) const; int lines() const;
  std::shared_ptr<Engine> e; Box room; float clock = 0, dt_ = 0, begins = 0; vector<Actor*> actors; vector<std::pair<string, V>> marks; string name; };
struct Film { Film(int argc, char** argv); vector<Line> say; float fps = 30, last = 0;
  const Line& line(int i) const; float end(float without) const { return say.empty() ? without : say.back().t1; } // end of the narration, or the given time
  template <class S> void add(float t0, float t1, const string& name) { list.push_back({t0, t1, name, [] { return std::unique_ptr<Scene>(new S); }}); }
  int run(); struct Item { float t0, t1; string name; std::function<std::unique_ptr<Scene>()> make; }; vector<Item> list; struct Opt { int w = 360, h = 640, f0 = 0, f1 = -1, step = 1, a = 3, b = 6; vector<float> stills; string out = "out", cache = "cache"; bool draft = false, again = false, list = false; Clean clean; bool calm = true, layers = false, times = false; } o; };
