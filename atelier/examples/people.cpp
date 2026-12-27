// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// people.cpp - a letter: she writes at a table, he comes in with a cup, sets it down, sits and talks to her; she looks up and smiles. Shows how people are made, dressed, moved and led.
#include "../engine/engine.h"
struct Letter : Scene {
  Human *she, *he; Thing *pen, *cup; const V seat1{-.62f, .45f, 0}, seat2{.70f, .45f, .05f}, spot{.24f, .807f, .10f}; const float T1 = PI / 2, T2 = -PI / 2; // two chairs that face each other
  void chair(V s, float turn) { Mat w = wood(0x7d5836); X at = shift(s.x, 0, s.z) * turnY(turn); Mesh m = box({.42f, .035f, .40f}, .006f).to(V(0, .4325f, 0)) + box({.40f, .22f, .02f}, .005f).to(V(0, .84f, -.20f)); for (float x : {-1.f, 1.f}) m += box({.035f, .415f, .035f}, .004f).to(V(x * .18f, .2075f, .17f)) + box({.035f, .95f, .035f}, .004f).to(V(x * .18f, .475f, -.20f)); still(m.to(at), w); }
  void build() override {
    subject = 1; space({-2.2f, -.05f, -1.6f}, {2.6f, 2.6f, 2.2f});
    still(sheet({-2.6f, 0, -1.6f}, {5.4f, 0, 0}, {0, 2.7f, 0}).fine(.2f), plaster(0xb9ab93)); still(sheet({-2.6f, 0, 2.8f}, {0, 0, -4.4f}, {0, 2.7f, 0}, [](V p) { return fabsf(p.z - .4f) < .7f && p.y > .9f && p.y < 2.2f; }).fine(.2f), plaster(0xb9ab93)); still(sheet({-2.6f, 0, 2.8f}, {5.4f, 0, 0}, {0, 0, -4.4f}).fine(.2f), wood(0x6f5238));
    window({-2.62f, .9f, 1.1f}, {0, 0, -1.4f}, {0, 1.3f, 0}, V(9, 9.6f, 11)); lamp({1.6f, 2.3f, 2.0f}, 0xffe2bc, 3.2f, .35f)->hidden(); film.exposure = 1.5f;
    still(box({.78f, .03f, .70f}, .006f).to(V(0, .745f, .05f)), wood(0x8a6238)); for (float x : {-.33f, .33f}) for (float z : {-.24f, .34f}) still(box({.045f, .73f, .045f}, .004f).to(V(x, .365f, z)), wood(0x8a6238)); chair(seat1, T1); chair(seat2, T2); still(sheet({-.27f, .7612f, .16f}, {.20f, 0, 0}, {0, 0, -.28f}), plain(0xf1ebdc, .85f));
    Who w; w.woman = 1; w.age = 34; w.seed = 12; w.skin = 0xd9a582; w.hair = TIED_BACK; w.hair_colour = 0x4a2d1c; w.eyes = 0x5a4a30; she = person(w, Outfit(DRESS, 0x44606b));
    Who m; m.age = 41; m.seed = 5; m.skin = 0xc99470; m.hair = SHORT_HAIR; m.hair_colour = 0x2a211c; m.grey = .15f; m.beard = .35f; m.moustache = .4f; he = person(m, Outfit(SHIRT, 0xc9c0ab, 0x4a4236).belted());
    pen = moving(lathe({{0, 0}, {.0006f, .0005f}, {.0045f, .014f}, {.0045f, .014f}, {.0045f, .14f}, {.0045f, .14f}, {0, .142f}}, 20), plain(0x20242c, .3f));
    cup = moving(lathe(smooth({{0, -.045f}, {0, -.045f}, {.034f, -.045f}, {.038f, -.038f}, {.038f, .045f}, {.038f, .045f}, {.0355f, .045f}, {.0355f, .045f}, {.034f, -.038f}, {0, -.040f}}), 40).to(turnZ(PI / 2)), plain(0xb8c4c0, .3f)); } // its axis lies along x, as a bar lies in a hand
  void at(float t) override {
    // he: walks in with the cup, sits down, sets it on the table, talks
    he->calm(); V in = he->before(seat2, T2); if (t < 3.0f) he->walk({1.55f, 0, 1.9f}, in, t, 0, 2.8f, T2); else he->sit(seat2, T2, t, prog(t, 3.0f, 4.1f), 0);
    X carried = grip(he->at("upperarm01.R") + rot(qaxis({0, 1, 0}, he->turn), V(.05f, -.30f, .34f)), {0, 1, 0}, rot(qaxis({0, 1, 0}, he->turn), V(.85f, 0, .5f))), down = grip(spot, {0, 1, 0}, {-.6f, 0, -.8f}); carried.p.y = max(carried.p.y, .90f); float set = ease(prog(t, 4.0f, 4.9f)), away = prog(t, 5.0f, 5.7f);
    X held{qmix(carried.q, down.q, set), mix(carried.p, down.p, set) + V(0, .05f, 0) * sinf(PI * set)}; he->hand(RIGHT, held, HOLD_CUP, .038f).elbow(RIGHT, {-.6f, -.8f, -.2f}).part(RIGHT, 1 - away); cup->pose = away > 0 ? down : held;
    he->gesture(t, prog(t, 5.6f, 6.2f)).look(t < 4.6f ? V(0, .95f, .1f) : she->at("head") + V(0, .05f, 0), .7f).blinks(t); if (t > 5.6f) he->speak(t, prog(t, 5.6f, 5.9f), 2);
    // she: writes, then looks up and smiles
    she->calm().sit(seat1, T1, t, 1, 0).bend(.12f); float up = ease(prog(t, 4.6f, 5.4f)); V tip(-.20f + .10f * fmodf(min(t, 4.6f) * .35f, 1.f), .7625f + .02f * up, .02f + .002f * sinf(t * 21) * (1 - up)); V lean = norm(V(-.35f, 1, .25f)); she->write(RIGHT, tip, lean); pen->pose = she->palm(RIGHT); she->reach(LEFT, {-.22f, .7625f, -.14f}, {0, -1, 0}, {1, 0, .35f}).elbow(LEFT, {.7f, -.6f, -.3f});
    she->look(mix(tip, he->at("head") + V(0, .05f, 0), up), .75f).blinks(t + 2).face("smile", .8f * prog(t, 5.6f, 6.3f));
    cam = t < 5.2f ? mix(look({.25f, 1.55f, 3.0f}, {.10f, .95f, 0}, 52), look({.10f, 1.45f, 2.5f}, {.02f, .98f, 0}, 52), ease(t / 5.2f)).open(.005f) : look({.95f, 1.36f, .95f}, she->at("head") + V(.02f, -.02f, 0), 32).open(.006f).cut(1); } };
int main(int c, char** v) { Film f(c, v); f.add<Letter>(0, f.end(7.5f), "people"); return f.run(); }
