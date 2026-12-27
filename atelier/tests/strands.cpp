// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// strands.cpp - hair from half a metre, one and five: second 0, 1, 2 wavy; 3, 4, 5 curls; the head turns all the time. Second 6 to 8: she walks past.
#include "../engine/engine.h"
#include "cast8.h"
struct Strands : Scene { Human *a, *b; void build() override { subject = .6f; space({-2.5f, -.05f, -1.5f}, {2.5f, 2.2f, 2}); auto p = eight(); Who w = p[3]; w.hair = LONG_WAVY; a = person(w, dressed(3)); b = person(p[1], dressed(1)); photo(*this); }
  void at(float t) override { int k = min(5, int(t + .001f)), far = k % 3; bool walks = t >= 6; Human& h = walks || k < 3 ? *a : *b; a->show = &h == a; b->show = &h == b; h.calm(); if (walks) h.walk({-1.6f, 0, 0}, {1.6f, 0, 0}, t, 5.6f, 8.4f, PI / 2); else h.stand({0, 0, 0}, 0, t); h.look(V(1.5f * sinf(t * 4), 1.6f, 2.f), .9f); V hd = walks ? V(0, 1.45f, 0) : V(0, h.who.seed == 11 ? 1.50f : 1.53f, .02f);
    cam = walks ? look({.2f, 1.5f, 2.6f}, hd, 46).cut(9) : far == 0 ? look(hd + V(.2f, .05f, .52f), hd + V(.05f, -.02f, 0), 30).cut(k) : far == 1 ? look(hd + V(.38f, .05f, .95f), hd, 25).cut(k) : look(hd + V(1.2f, 0, 4.85f), hd - V(0, .3f, 0), 15).cut(k); } };
int main(int c, char** v) { Film f(c, v); f.add<Strands>(0, 8, "strands"); return f.run(); }
