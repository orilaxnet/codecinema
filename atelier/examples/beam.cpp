// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// beam.cpp - a plain concrete beam on two supports under an even load: it sags, cracks from the underside at mid-span, and breaks in two.
// The sag is drawn about fifty times too large, as in a textbook figure; its shape is the elastic line of an evenly loaded beam, plus a kink at every crack.
#include "../engine/engine.h"
const float HALF = 1.6f, SUP = 1.4f, H = .30f, W = .22f, Y0 = .62f, TOP = Y0 + H; // metres: half length, supports, height, width, underside, top
const float T0 = .8f, CRACK = 2.3f, BREAK = 4.6f;                                 // seconds: load starts, first crack, collapse
struct Beam : Scene {
  Rubble *beam, *props; vector<Thing*> arrows; Thing* bar;
  struct Kink { float x, open, close, most; };                                    // a crack: place, when it opens, when it closes again, largest turn
  static float load(float t) { return prog(t, T0, BREAK); }
  static void line(float x, float t, float& down, float& slope) {                 // how far the axis has gone down at x, and its slope
    float s = fabsf(x) / SUP, d = .016f * load(t), side = x < 0 ? -1.f : 1.f; down = d * (s < 1 ? 1 - 1.2f * s * s + .2f * s * s * s * s : 1.6f * (1 - s)); slope = d * side / SUP * (s < 1 ? -2.4f * s + .8f * s * s * s : -1.6f);
    static const Kink kinks[] = {{.03f, CRACK, 99, .040f}, {-.22f, 2.9f, 3.8f, .006f}, {.27f, 3.1f, 3.9f, .006f}, {-.46f, 3.4f, 4.0f, .004f}, {.50f, 3.5f, 4.0f, .004f}};
    for (auto& k : kinks) { float g = prog(t, k.open, BREAK), turn = k.close > BREAK ? k.most * (.12f * sstep(0, .06f, g) + .88f * g * g * g) : k.most * sstep(k.open, k.open + .3f, t) * (1 - .6f * sstep(k.close, BREAK, t)); // one crack wins, the others close a little
      down += turn * (x < k.x ? (x + SUP) * (SUP - k.x) : (SUP - x) * (SUP + k.x)) / (2 * SUP); slope += turn * (x < k.x ? SUP - k.x : -SUP - k.x) / (2 * SUP); } }
  static V bent(V p, float t) { float d, s, axis = Y0 + H * mix(.5f, .92f, prog(t, CRACK, BREAK)); line(p.x, t, d, s); return {p.x + (p.y - axis) * s, p.y - d, p.z}; } // sections turn about an axis that climbs as the crack climbs
  void build() override {
    subject = 1.6f; space({-2.6f, -.02f, -1.4f}, {2.6f, 2.6f, 1.6f}); detail = .08f; studio(); backdrop(); air.dust = 1.2f;
    Mat grey = concrete(0xb4b3ae), fresh = broken(0xa3a099), block = plain(0xc9c8c4, .8f), steel = plain(0x59626b, .45f), red = plain(0xd23a1e, .5f); // red is the load, and nothing else
    beam = breakable(box({2 * HALF, H, W}, .006f).to(V(0, Y0 + H / 2, 0)), grey, fresh, Cracks{24, .035f}.cut_through({1, .22f, 0}).chipped(0)); beam->density = 2400; beam->strength = 99; // tall narrow pieces: cracks run up from below
    beam->group({{.03f - 1, TOP, 0}, {.03f + 1, TOP, 0}});                         // what falls together: left and right of the middle crack
    vector<Mesh> s; for (float x : {-SUP, SUP}) s.push_back(box({.34f, Y0 - .14f, .34f}, .008f).to(V(x, (Y0 - .14f) / 2, 0)));
    s.push_back(extrude({{-.10f, 0}, {.10f, 0}, {.008f, .1395f}, {-.008f, .1395f}}, .30f, .003f).to(V(-SUP, Y0 - .14f, 0)));                       // left: a knife edge, the beam can turn
    s.push_back(cylinder(.0697f, .30f, .003f, 40).to(shift(SUP, Y0 - .07f, 0) * turnX(PI / 2)));                                                   // right: a roller, it can also slide
    props = stones({s[0], s[1]}, block, block); stones({s[2], s[3]}, steel, steel); // bodies that are never let go
    for (int i = 0; i < 9; i++) arrows.push_back(moving(lathe({{0, 0}, {.042f, .105f}, {.013f, .105f}, {.013f, 1}, {0, 1}}, 28), red)); bar = moving(box({2 * SUP + .026f, .022f, .022f}, .003f), red); }
  void step(float, float) override {
    if (!now(BREAK)) return;
    beam->let_go(0, {0, -.2f, 0}, {0, 0, -.25f}); beam->let_go(1, {0, -.2f, 0}, {0, 0, .25f}); V m(.03f, Y0 - .03f, 0); puff(m, .10f, .35f, {0, -.3f, .2f});
    for (int k = 0; k < 6; k++) spray(m + V(0, .05f * k, .04f * (k % 3 - 1)), {0, -1, .3f}, 26, .7f, .008f, {0xb9b6ae, 0x9d9a93}, 1.f); }
  void at(float t) override {
    float b = min(t, BREAK), gone = ease((t - BREAK) / .35f), tall = (.16f + .50f * load(t)) * ease(t / .6f) * (1 - gone), rail = TOP + .012f + tall; // arrows grow with the load
    beam->bend = [b](V p) { return bent(p, b); };
    for (int i = 0; i < 9; i++) { float x = (i / 4.f - 1) * SUP, d, s; line(x, b, d, s); float tip = TOP + .006f - d, len = rail - tip; arrows[i]->show = tall > .12f; arrows[i]->pose = shift(x, tip, 0); arrows[i]->bend = [len](V p) { if (p.y > .11f) p.y = len; return p; }; }
    bar->pose = shift(0, rail, 0); bar->show = tall > .12f;
    float d, s; line(.03f, b, d, s); mark("load", {0, rail, 0}); mark("left support", {-SUP, Y0 - .1f, .15f}); mark("right support", {SUP, Y0 - .1f, .15f}); mark("crack", {.03f, Y0 - d, W / 2}); mark("mid-span", {0, TOP - d, W / 2});
    cam = t < 2.5f ? mix(look({1.5f, 1.55f, 7.4f}, {0, .92f, 0}, 30), look({1.1f, 1.40f, 7.0f}, {0, .90f, 0}, 30), ease(t / 2.5f)) : t < 4.1f ? mix(look({.30f, .62f, 2.0f}, {.02f, .76f, 0}, 34), look({.22f, .60f, 1.75f}, {.02f, .75f, 0}, 34), prog(t, 2.5f, 4.1f)).cut(1) : look({.9f, 1.25f, 7.0f}, {0, .85f, 0}, 30).cut(2); } };
int main(int c, char** v) { Film f(c, v); f.add<Beam>(0, f.end(7), "beam"); return f.run(); }
