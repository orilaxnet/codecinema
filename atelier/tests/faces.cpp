// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// faces.cpp - eight different people, close: second = person + a third of a second for each side (front, three-quarter, profile)
#include "../engine/engine.h"
#include "cast8.h"
struct Faces : Scene { vector<Human*> h;
  void build() override { subject = .35f; space({-1, -.05f, -1}, {1, 2.2f, 1.5f}); auto p = eight(); for (int k = 0; k < 8; k++) h.push_back(person(p[k], dressed(k))); photo(*this); }
  void at(float t) override { int k = min(int(t + 1e-3f), int(h.size()) - 1); int s = min(2, int((t - k) * 3 + .02f)); for (int i = 0; i < int(h.size()); i++) h[i]->show = i == k; Human& a = *h[k]; a.calm(); a.stand({0, 0, 0}); V hd = a.at("head") + V(0, .055f, .06f); float an = s * .5f * PI * .5f; if (s == 1) an = .7f; V d(sinf(an), .03f, cosf(an)); a.gaze = s == 0 ? hd + d * 3.f : s == 1 ? hd + V(.9f, 0, 3) : hd + V(0, 0, 3); cam = look(hd + d * 1.25f + V(0, 0, -.03f), hd + V(0, 0, s == 2 ? -.05f : -.02f), 15).cut(int(t * 3)); } };
int main(int c, char** v) { Film f(c, v); f.add<Faces>(0, 8, "faces"); return f.run(); }
