// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// hairs.cpp - eight kinds of hair, each at 1 m (second k) and at 5 m (second k + 8), and from behind (k + 16)
#include "../engine/engine.h"
#include "cast8.h"
struct Hairs_ : Scene { vector<Human*> h; void build() override { subject = .6f; space({-1.5f, -.05f, -1.5f}, {1.5f, 2.2f, 2}); auto p = eight(); auto add = [&](int k, HairStyle s, Colour c, float beard, float mou, float len = 1) { Who w = p[k]; w.hair = s; w.hair_colour = c; w.beard = beard; w.moustache = mou; w.hair_length = len; h.push_back(person(w, dressed(k))); };
    add(2, SHORT_HAIR, 0x1c1714, 0, 0); add(3, LONG_STRAIGHT, 0xb08a4e, 0, 0); add(3, LONG_WAVY, 0x5a2f1c, 0, 0); add(1, TIGHT_CURLS, 0x17110e, 0, 0); add(3, TIED_BACK, 0x3b2417, 0, 0); add(6, BALD_RIM, 0x9a948c, 0, 0); add(7, SHORT_HAIR, 0x6b4323, 1, .7f); add(4, SHORT_HAIR, 0x2a1f19, 0, 1); photo(*this); }
  void at(float t) override { int k = min(23, int(t + .01f)), q = k % 8, m = k / 8; for (int i = 0; i < 8; i++) h[i]->show = i == q; Human& a = *h[q]; a.calm(); a.stand({0, 0, 0}, m == 2 ? PI * .8f : 0); V hd = a.at("head") + V(0, .03f, 0); a.gaze = hd + V(.6f, 0, 3); a.face("smile", .25f); cam = m == 1 ? look(hd + V(1.2f, 0, 4.85f), hd - V(0, .6f, 0), 22).cut(k) : look(hd + V(.38f, .05f, .95f), hd - V(0, .05f, 0), 25).cut(k); } };
int main(int c, char** v) { Film f(c, v); f.add<Hairs_>(0, 24, "hairs"); return f.run(); }
