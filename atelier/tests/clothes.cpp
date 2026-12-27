// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// clothes.cpp - six kinds of clothes (second / 8) in eight poses (second % 8): stand, walk, run, sit, kneel, bend, reach up, fall
#include "../engine/engine.h"
#include "cast8.h"
struct Clothes_ : Scene { vector<Human*> h; Thing* stool;
  void build() override { subject = 1.f; space({-2, -.05f, -2}, {2, 2.4f, 2}); auto p = eight(); p[3].hair = TIED_BACK; p[4].hair = SHORT_HAIR; p[7].hair_length = .8f; p[7].beard = 0; p[2].age = 31;
    h = {person(p[4], Outfit(SHIRT, 0xb9c7d6, 0x3b3a44).belted()), person(p[3], Outfit(DRESS, 0x8c2f39)), person(p[1], Outfit(LONG_COAT, 0x5a4a3a, 0x2c2c33)), person(p[7], Outfit(OLD_COAT, 0x6b4f38, 0x3a2f28, 0x201813)), person(p[2], Outfit(WORK_JACKET, 0xc9702a, 0x3a4456).with(HELMET, 0xe8b820).mittens(0x6a5a48)), person(p[6], Outfit(WINTER_JACKET, 0xa81a1e, 0x1d1f24, 0x1d1a18).with(HOOD, 0x333333).mittens())};
    stool = moving(cylinder(.19f, .43f, .01f, 40).to(V(0, .215f, 0)), wood()); photo(*this); }
  void at(float t) override { int k = int(t + .01f), q = k % 8, w = min(5, k / 8); for (int i = 0; i < 6; i++) h[i]->show = i == w; Human& a = *h[w]; a.calm(); V o; float tn = .45f; stool->show = q == 3;
    switch (q) { case 0: a.stand(o, tn, 1); break; case 1: a.walk({-1, 0, -1.4f}, {.6f, 0, .8f}, 1.84f, 0, 3); break; case 2: a.run({-1.6f, 0, -2.4f}, {1.2f, 0, 1.8f}, 1.0f, 0, 2); break; case 3: a.sit({0, .43f, 0}, tn, 0, 1, 0); break; case 4: a.kneel(o, tn); break; case 5: a.stand(o, tn).bend(1.0f); break; case 6: a.stand(o, tn); a.reach(RIGHT, a.at("upperarm01.R") + V(-.1f, .6f, .15f), {0, 0, 1}, {0, 1, 0}); break; case 7: a.fall({0, 1, 0}, tn, 1); break; }
    a.look(a.at("head") + V(.8f, 0, 2)); V c = q == 7 ? V(0, 1, 0) : V(0, .88f, 0); if (q == 2) c = V(-.1f, .9f, -.1f); cam = look(c + V(0, .2f, 5.2f), c, 20.5f).cut(k); } };
int main(int c, char** v) { Film f(c, v); f.add<Clothes_>(0, 48, "clothes"); return f.run(); }
