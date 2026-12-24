// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// first.cpp - the small scene of the manual: a pot turns on a table by a window, then the camera cuts closer.
#include "../engine/engine.h"
struct First : Scene {
  Thing* pot;
  void build() override {
    subject = .4f; space({-1.5f, -.05f, -1}, {1.5f, 2.2f, 2});                       // size of what we look at; the box where things happen
    still(sheet({-1.5f, 0, -1}, {3, 0, 0}, {0, 2.2f, 0}), plaster(0xb9ad98));        // back wall
    still(sheet({-1.5f, 0, 2}, {0, 0, -3}, {0, 2.2f, 0}, [](V p) { return fabsf(p.z - .3f) < .5f && p.y > .7f && p.y < 1.8f; }), plaster(0xb9ad98)); // left wall with a hole
    window({-1.52f, .7f, .8f}, {0, 0, -1}, {0, 1.1f, 0}, V(9, 10, 12)); sun({-.8f, .55f, .15f});
    still(sheet({-1.5f, 0, 2}, {3, 0, 0}, {0, 0, -3}), tiles()); still(box({1.4f, .05f, .8f}, .004f).to(V(0, .475f, 0)), wood().relief(.4f));
    pot = moving(lathe(smooth({{0, 0}, {0, 0}, {.055f, 0}, {.055f, 0}, {.11f, .09f}, {.095f, .16f}, {.045f, .20f}, {.062f, .24f}, {.062f, .24f}, {.055f, .24f}, {.055f, .24f}, {.036f, .20f}, {.085f, .15f}, {.09f, .08f}, {0, .015f}, {0, .015f}})).of(stone(0xa8583a).sized(.12f).relief(.5f)) + sweep(curve({{.08f, .15f, 0}, {.16f, .17f, 0}, {.15f, .09f, 0}, {.08f, .06f, 0}}), .009f).of(stone(0xa8583a).sized(.12f).relief(.5f))); }
  void at(float t) override {
    pot->pose = shift(0, .5f, 0) * turnY(1.2f * t);
    cam = t < 2 ? mix(look({.5f, .95f, 1.5f}, {0, .6f, 0}, 34), look({.3f, .85f, 1.2f}, {0, .6f, 0}, 34), ease(t / 2)).open(.004f) : look({.25f, .72f, .6f}, {0, .62f, 0}, 34).open(.004f).cut(1); } };
int main(int c, char** v) { Film f(c, v); f.add<First>(0, f.end(4), "first"); return f.run(); }
