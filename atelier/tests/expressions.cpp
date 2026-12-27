// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// expressions.cpp - one expression per second, on two people in turn
#include "../engine/engine.h"
#include "cast8.h"
static const char* E[] = {"neutral", "smile", "surprise", "fear", "sad", "angry", "thinking", "A", "E", "O", "M", "blink", "up", "down", "left", "right"};
struct Ex : Scene { Human* h[2]; void build() override { subject = .35f; space({-1, -.05f, -1}, {1, 2.2f, 1.5f}); auto p = eight(); p[3].hair = TIED_BACK; h[0] = person(p[3], dressed(3)); h[1] = person(p[2], dressed(2)); photo(*this); }
  void at(float t) override { int k = min(31, int(t + .01f)), w = k / 16; string n = E[k % 16]; for (int i = 0; i < 2; i++) h[i]->show = i == w; Human& a = *h[w]; a.calm(); a.stand({0, 0, 0}); V hd = a.at("head") + V(0, .045f, .06f); a.gaze = hd + V(.05f, 0, 3); if (n == "up") a.gaze.y += 2; else if (n == "down") a.gaze.y -= 1.9f; else if (n == "left") a.gaze.x -= 2.2f; else if (n == "right") a.gaze.x += 2.2f; else a.face(n); cam = look(hd + V(.16f, .02f, 1.25f), hd + V(0, 0, 0), 11.5f).cut(k); } };
int main(int c, char** v) { Film f(c, v); f.add<Ex>(0, 32, "expressions"); return f.run(); }
