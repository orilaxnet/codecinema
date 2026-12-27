// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// quiet.cpp - a clip in which nothing moves but the camera, slowly: stone, wood, cloth, brass, glass and a head of hair by a window and a lamp. Whatever flickers here is noise.
#include "../engine/engine.h"
#include "cast8.h"
struct Quiet : Scene { Human* h;
  void build() override { subject = .6f; space({-1.6f, -.05f, -1}, {1.6f, 2.3f, 2}); film.exposure = .6f;
    still(sheet({-1.6f, 0, -1}, {3.2f, 0, 0}, {0, 2.3f, 0}), plaster(0xb9ad98)); still(sheet({-1.6f, 0, 2}, {0, 0, -3}, {0, 2.3f, 0}, [](V p) { return fabsf(p.z - .4f) < .6f && p.y > .8f && p.y < 2; }), plaster(0xb9ad98)); still(sheet({-1.6f, 0, 2}, {3.2f, 0, 0}, {0, 0, -3}), tiles());
    window({-1.62f, .8f, 1}, {0, 0, -1.2f}, {0, 1.2f, 0}, V(9, 10, 12)); sun({-.8f, .55f, .15f}); lamp({1.2f, 1.9f, 1.4f}, 0xffe0b8, 1.6f, .2f)->hidden();
    still(box({1.5f, .05f, .7f}, .004f).to(V(0, .775f, 0)), wood().relief(.4f)); still(rough_box({.24f, .16f, .18f}, .5f, 3).to(V(-.48f, .88f, .05f)), stone()); still(lathe(smooth({{0, 0}, {0, 0}, {.05f, 0}, {.05f, 0}, {.09f, .08f}, {.04f, .20f}, {.05f, .24f}, {0, .24f}})).to(V(-.16f, .8f, -.05f)), metal(0xe6c88e, .25f).worn(.4f));
    still(sheet({.05f, .803f, .30f}, {.35f, 0, 0}, {0, 0, -.30f}), cloth(0x9c4a3a)); moving(ball({.05f, .05f, .05f}), glass())->pose = shift(.05f, .851f, .17f);
    Who w = eight()[3]; w.hair = LONG_WAVY; h = person(w, dressed(3)); }
  void at(float t) override { h->calm(); h->stand({.42f, 0, -.42f}, -.35f); h->look({-.4f, 1.4f, 3}); cam = mix(look({-.25f, 1.38f, 1.95f}, {.02f, 1.18f, -.1f}, 44), look({.05f, 1.34f, 1.80f}, {.06f, 1.20f, -.1f}, 44), t / 3).open(.003f); } };
int main(int c, char** v) { Film f(c, v); f.add<Quiet>(0, 3, "quiet"); return f.run(); }
