// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// six.cpp - six people who stand together and talk: what several people cost in every frame
#include "../engine/engine.h"
#include "cast8.h"
struct Six : Scene { Human* h[6];
  void build() override { subject = 1; space({-2.2f, -.05f, -1.4f}, {2.2f, 2.3f, 1.6f}); auto p = eight(); const int who[6] = {1, 2, 3, 4, 5, 7}; const Outfit o[6] = {Outfit(DRESS, 0xc08a2e), Outfit(T_SHIRT, 0x39424e), Outfit(LONG_COAT, 0x5b4a3a), Outfit(SHIRT, 0x4d6175).belted(), Outfit(SWEATER, 0x6d5a78), Outfit(WINTER_JACKET, 0x8a6a4a)}; for (int i = 0; i < 6; i++) h[i] = person(p[who[i]], o[i]); photo(*this); }
  void at(float t) override { for (int i = 0; i < 6; i++) { Human& a = *h[i]; float x = (i - 2.5f) * .62f; a.calm(); a.stand({x, 0, -.35f + .12f * x * x}, -.35f * x, t + i * 3); a.gesture(t + i, .3f + .7f * h01(i, int(t))); a.blinks(t + i); a.face("smile", .3f); if (i == int(t * .7f) % 6) a.speak(t, .9f, i); a.look({.3f * x, 1.5f, 1.5f}, .6f); } cam = mix(look({.3f, 1.5f, 4.3f}, {0, 1.05f, 0}, 48), look({-.1f, 1.5f, 3.9f}, {0, 1.08f, 0}, 48), t / 4); } };
int main(int c, char** v) { Film f(c, v); f.add<Six>(0, 4, "six"); return f.run(); }
