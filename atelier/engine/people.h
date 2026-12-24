// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// people.h - people from numbers: a standing person whose hands you lead (Actor), and a robed figure in one piece for groups and pictures (Person).
#pragma once
#include "clay.h"
enum { SKIN = 1, HAIR = 2, EYE = 3 }; enum { RIGHT = 0, LEFT = 1 }; enum { FIST, OPEN, FLAT };
struct Look { V skin = hex(0xd9a27c), hair = hex(0x5a3a22); float hairLen = .5f, beard = .4f, bald = 0, age = .3f, nose = 1, width = 1, gazeX = 0, gazeY = 0, mouth = 0, wave = 1; int seed = 1; bool cap = false; };
struct Clothes { Colour shirt = 0xd6cab2, belt = 0x4a2e1c, breeches = 0x4c4136, hose = 0xa89c86, shoes = 0x3a2618, cap = 0x7a3a2a; bool has_cap = true, has_belt = true; float hem = .13f /*metres under the hip: .13 tunic, .75 long robe*/; };
// the frame of a hand that holds something: origin in the middle of the fist, x along the bar it holds, y from the wrist to the knuckles, z out of the palm
inline X grip(V at, V bar, V palm) { V x = norm(bar), z = norm(palm - x * dot(palm, x)); return aim(at, cross(z, x), z); }
struct Hands; struct Clad;
struct Actor { V feet; float turn = 0 /*0 looks towards +z*/; V hip{0, .93f, 0}, lean{.04f, 0, .07f}, gaze{0, 1.5f, 5} /*world point looked at when built*/, elbows[2] = {{-.5f, -.8f, -.3f}, {.5f, -.8f, -.3f}} /*where each elbow points, own frame*/;
  Look face; Clothes wear; int fist[2] = {FIST, FIST}; Mesh tool[2]; // tool: in the frame of its hand
  X hand[2] = {{Q(), {-.3f, 1.0f, .3f}}, {Q(), {.3f, 1.0f, .3f}}}; // world, set in at()
  std::shared_ptr<Clad> body; };
struct Person { V hip{0, .95f, 0}, lean{0, 0, 0}; float turn = 0 /*shoulders*/, yaw = 0, pitch = 0, roll = 0 /*head*/; V hl, hr; V el{-.3f, -.6f, -.1f}, er{.3f, -.6f, -.1f}; // hand targets and elbow hints; l is on the viewer's left
  V fl{0, 1, 0}, pl{0, 0, 1}, fr{0, 1, 0}, pr{0, 0, 1}; float cl[5] = {.15f, .15f, .2f, .25f, .3f}, cr[5] = {.15f, .15f, .2f, .25f, .3f}; float spread = 1; // finger direction, palm direction, curls
  Look look; V robe, mantle; int side = 1; /*mantle over viewer's right (1), left (-1), none (0)*/ float girth = 1; int seed = 1; };
struct Dressed { Mesh body, robe, mantle; };
Dressed dress(Person p, float voxel, int steps = 260); // voxel: grid of the body in metres, .004 near, .008 far
std::function<float(V, float, int)> strands(float deep = .0022f, float per_metre = 95); // a Clay skin that combs hair
