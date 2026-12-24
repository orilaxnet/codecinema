// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// machine.cpp - a brass machine with turning gears on a workbench under a lamp: moving things, metal, glass, a lamp that is switched on, a cut.
#include "../engine/engine.h"
const float M = .006f; // size of the teeth; radius of a wheel = teeth * M / 2
const float UP = .046f;  // height of the plinth: the lower wheel is wider than its axle is high
static Mesh gear(int n, float width, int spokes = 0) { // teeth round the z axis, tooth 0 at angle 0
  Outline o; float r = n * M / 2; const float at[6] = {-.27f, -.13f, 0, .13f, .27f, .5f}, h[6] = {-1.2f, .85f, 1, .85f, -1.2f, -1.25f};
  for (int i = 0; i < n; i++) for (int k = 0; k < 6; k++) { float a = (i + at[k]) * 2 * PI / n, q = r + h[k] * M; o.push_back({q * cosf(a), q * sinf(a)}); }
  vector<Outline> holes; for (int s = 0; s < spokes; s++) { Outline w; float a = .20f, in = r * .30f, out = r - 3.2f * M; for (int k = 0; k <= 8; k++) { float b = (s + mix(a, 1 - a, k / 8.f) * .9f + .05f) * 2 * PI / spokes; w.push_back({out * cosf(b), out * sinf(b)}); } for (int k = 4; k >= 0; k--) { float b = (s + mix(.36f, .64f, k / 4.f)) * 2 * PI / spokes; w.push_back({in * cosf(b), in * sinf(b)}); } holes.push_back(w); }
  return extrude(o, width, .0008f, holes) + cylinder(max(.010f, r * .20f), width * 1.7f, .001f).to(turnX(PI / 2)); }
struct Machine : Scene {
  struct Wheel { Thing* t; V at; float speed, phase; }; vector<Wheel> wheels; Thing *crank, *leaf; Lamp* light;
  void wheel(int n, V at, float speed, float phase, Mat m, int spokes) { wheels.push_back({moving(gear(n, .011f, spokes), m), at, speed, phase}); }
  void build() override {
    subject = .3f; detail = .018f; space({-.75f, -.06f, -.45f}, {.75f, .95f, 1.0f});
    Mat brass = metal(0xe6c88e, .25f).worn(.35f), steel = metal(0x9a9a9c, .24f).worn(.3f), oak = wood(0x7a5a40).worn(.4f), iron = metal(0x3d4540, .42f).worn(.5f);
    for (int k = 0; k < 4; k++) still(box({1.7f, .045f, .238f}, .003f).to(V(0, -.0225f, -.34f + k * .24f)).shifted({k * .31f, 0, k * .27f}), oak);
    still(sheet({-1.6f, -.8f, -.48f}, {3.2f, 0, 0}, {0, 2.4f, 0}, nullptr, .04f), plaster(0x76827a)); still(box({1.6f, .09f, .02f}, .004f).to(V(0, .045f, -.465f)), oak);
    // frame: foot, two plates held apart by pillars
    still(box({.40f, .028f + UP, .15f}, .005f).to(V(0, .014f + UP / 2, 0)), iron);
    Outline plate = {{-.17f, .02f}, {.17f, .02f}, {.17f, .07f}, {.115f, .13f}, {.115f, .30f}, {.07f, .345f}, {-.07f, .345f}, {-.115f, .30f}, {-.115f, .13f}, {-.17f, .07f}};
    still(extrude(plate, .006f, .001f).to(V(0, UP, -.045f)), brass); still(extrude(plate, .006f, .001f, {circle(.066f, 40, {0, .225f}), rect(.20f, .045f, {0, .078f})}).to(V(0, UP, .045f)), brass);
    for (float x : {-.15f, .15f}) still(lathe({{0, -.05f}, {.006f, -.05f}, {.0085f, -.042f}, {.005f, -.03f}, {.0045f, 0}, {.005f, .03f}, {.0085f, .042f}, {.006f, .05f}, {.005f, .054f}, {0, .055f}}, 24).to(shift(x, .045f + UP, 0) * turnX(PI / 2)), steel);
    // the train: each wheel turns the next; phase puts a tooth into a gap
    wheel(40, {0, .225f + UP, .066f}, .5f, 0, brass, 5); wheel(14, {.0f, .063f + UP, .066f}, -.5f * 40 / 14, PI / 14 + PI / 2 * (1 - 40 / 14.f), steel, 0); wheel(32, {.0f, .063f + UP, .082f}, -.5f * 40 / 14, 0, brass, 4); wheel(12, {.132f, .063f + UP, .082f}, .5f * 40 / 14 * 32 / 12, PI / 12, steel, 0);
    for (auto& w : wheels) still(cylinder(.0042f, .15f, .001f, 20).to(shift(w.at.x, w.at.y, .025f) * turnX(PI / 2)), steel);
    crank = moving(sweep(curve({{0, 0, 0}, {0, 0, .03f}, {.015f, 0, .04f}, {.06f, 0, .04f}, {.07f, 0, .05f}, {.07f, 0, .06f}}, 6), .0042f, .0042f, 12).of(steel) + lathe({{0, 0}, {.006f, 0}, {.010f, .012f}, {.009f, .034f}, {.005f, .042f}, {0, .043f}}, 24).to(shift(.07f, 0, .055f) * turnX(PI / 2)).of(wood(0x4a2a18).rough(.35f)));
    // a leaf spring that clicks over the teeth: a strip with a nose, bent in at(); .fine() gives it points to bend at
    still(box({.022f, .050f, .030f}, .0015f).to(V(.110f, .337f + UP, .060f)), steel); leaf = moving(extrude({{0, 0}, {.0985f, 0}, {.102f, -.008f}, {.1055f, 0}, {.110f, .003f}, {.110f, .0042f}, {.105f, .0012f}, {0, .0012f}}, .010f, .0002f).fine(.006f), metal(0xc4c6ca, .5f));
    // on the bench: an oil bottle, a screwdriver, screws
    moving(lathe({{0, 0}, {.026f, 0}, {.030f, .004f}, {.030f, .062f}, {.024f, .078f}, {.010f, .088f}, {.010f, .104f}, {.012f, .106f}, {0, .107f}}, 48), glass(0xdfeee2))->pose = shift(-.170f, .0005f, .135f); still(lathe({{0, .004f}, {.0265f, .005f}, {.0265f, .038f}, {0, .0382f}}, 40).to(V(-.170f, .0005f, .135f)), plain(0x8a4a08, .2f));
    X d = shift(.20f, .0125f, .20f) * turnY(.5f) * turnZ(PI / 2); still(lathe({{0, -.055f}, {.009f, -.054f}, {.0125f, -.04f}, {.0095f, -.012f}, {.012f, 0}, {.007f, .006f}, {0, .007f}}, 28).to(d), wood(0x8c2f1c).rough(.3f)); still(cylinder(.0032f, .11f, .0005f, 16).to(d * shift(0, .06f, 0)), steel);
    still(repeat(lathe({{0, 0}, {.007f, 0}, {.0068f, .003f}, {.0025f, .0042f}, {.0024f, .018f}, {0, .019f}}, 16), 7, [](int i) { return shift(-.10f + .034f * i + .012f * h01(i, 1), .0068f, .19f + .07f * h01(i, 2)) * turnY(6 * h01(i, 3)) * turnX(1.35f); }), brass);
    V head(-.27f, .60f + UP, .20f), to = norm(V(.30f, -.50f, -.12f)); X h = aim(head, -to, {0, 0, 1}); // the lamp on its arm
    still(lathe({{.026f, .055f}, {.030f, .050f}, {.075f, -.045f}, {.0735f, -.046f}, {.028f, .048f}, {.0f, .052f}, {.0f, .056f}, {.026f, .056f}}, 48).to(h), metal(0x2f5a48, .3f)); still(sweep(curve({h.at({0, .055f, 0}), h.at({0, .11f, 0}), {-.44f, .60f + UP, .05f}, {-.50f, .30f, -.10f}, {-.48f, .02f, -.12f}}, 10), .007f), steel); still(cylinder(.07f, .02f, .004f).to(V(-.48f, .01f, -.12f)), iron);
    light = &lamp(h.at({0, -.012f, 0}), 0xffdcb4, 1.7f, .022f)->shade(to, 92).dims(); lamp({.75f, .75f, .95f}, 0xb4c8e4, .30f, .28f)->hidden(); lamp({-.85f, .35f, .75f}, 0xc8d0dc, .10f, .22f)->hidden(); sky.top = sky.side = V(.05f, .06f, .08f); sky.ground = V(.03f);
    air.haze = .03f; film.exposure = 1.1f; film.contrast = 1.08f; }
  void at(float t) override {
    float run = max(0.f, t - .8f), a = run - (1 - expf(-run * 2)) / 2; // starts slowly
    for (auto& w : wheels) w.t->pose = shift(w.at) * turnZ(w.phase + w.speed * a * 2);
    { float turned = wheels[0].speed * a * 2 / (2 * PI) * 40, f = turned - floorf(turned + .5f), d = 1.7f * M * sstep(.40f, .10f, fabsf(f)); // how far the tooth lifts the nose
      leaf->pose = shift(.105f, .3494f + UP, .066f) * turnY(PI); leaf->bend = [d](V p) { float s = p.x / .102f; p.y += d * s * s * (3 - s) / 2; return p; }; mark("leaf spring", {.003f, .3494f + UP, .066f}); }
    crank->pose = shift(.132f, .063f + UP, .088f) * turnZ(wheels[3].speed * a * 2); light->power = sstep(.3f, .5f, t);
    cam = t < 3 ? mix(look({.32f, .38f, 1.0f}, {.012f, .20f, 0}, 29), look({.18f, .34f, .86f}, {.012f, .20f, 0}, 29), ease(t / 3)).open(.004f, 0) : t < 5 ? look({.16f - .02f * t, .43f + UP, .42f}, {.035f, .325f + UP, .066f}, 27).open(.0025f).cut(2) : look({.20f + .01f * t, .16f + UP, .40f}, {.04f, .11f + UP, .07f}, 34).open(.0035f).cut(1); } };
int main(int c, char** v) { Film f(c, v); f.add<Machine>(0, f.end(8), "machine"); return f.run(); }
