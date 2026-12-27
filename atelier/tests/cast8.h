// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// cast8.h - the eight people of the tests, and their light
#pragma once
inline vector<Who> eight() { vector<Who> p(8);
  p[0].age = 7; p[0].woman = 1; p[0].skin = 0xe8b797; p[0].hair = LONG_STRAIGHT; p[0].hair_colour = 0x8a5a30; p[0].eyes = 0x5f7f96; p[0].seed = 3;
  p[1].age = 24; p[1].woman = 1; p[1].african = .85f; p[1].skin = 0x6e432c; p[1].hair = TIGHT_CURLS; p[1].hair_colour = 0x15100d; p[1].eyes = 0x2e1a10; p[1].seed = 11;
  p[2].age = 26; p[2].asian = .9f; p[2].skin = 0xd9a67c; p[2].hair = SHORT_HAIR; p[2].hair_colour = 0x14110f; p[2].eyes = 0x34200f; p[2].seed = 21;
  p[3].age = 46; p[3].woman = 1; p[3].skin = 0xe3b092; p[3].hair = BOB; p[3].hair_colour = 0x7a3b1c; p[3].eyes = 0x5b6d3c; p[3].seed = 34;
  p[4].age = 48; p[4].african = .35f; p[4].skin = 0xa86f48; p[4].hair = SHORT_HAIR; p[4].hair_colour = 0x1c1512; p[4].grey = .25f; p[4].beard = .3f; p[4].moustache = .7f; p[4].eyes = 0x3a2413; p[4].seed = 45;
  p[5].age = 76; p[5].woman = 1; p[5].skin = 0xe6bb9f; p[5].hair = TIED_BACK; p[5].hair_colour = 0xc9c4bc; p[5].grey = .9f; p[5].eyes = 0x6f8797; p[5].seed = 57;
  p[6].age = 74; p[6].skin = 0xdca585; p[6].hair = BALD_RIM; p[6].hair_colour = 0xb9b4ad; p[6].grey = .9f; p[6].eyes = 0x6b7f8a; p[6].seed = 63; p[6].weight = .62f;
  p[7].age = 33; p[7].skin = 0xe2ab86; p[7].hair = LONG_WAVY; p[7].hair_colour = 0xa9793f; p[7].eyes = 0x4c6d86; p[7].seed = 78; p[7].beard = .9f; p[7].moustache = .8f; p[7].muscle = .7f; return p; }
inline Outfit dressed(int k) { const Outfit o[8] = {{T_SHIRT, 0x7fa08c}, {DRESS, 0xc08a2e}, {T_SHIRT, 0x39424e}, {SHIRT, 0xd9d2c4}, {SHIRT, 0x4d6175}, {SWEATER, 0x6d5a78}, {SWEATER, 0x4b5a4a}, {SHIRT, 0x8a6a4a}}; return o[k & 7]; }
inline void photo(Scene& s) { s.backdrop(0x8d9296, 5); s.film.exposure = 1; float y = 1.6f; s.lamp({-1.3f, y + .7f, 1.5f}, 0xfff1e2, 2.9f, .30f)->hidden(); s.lamp({1.7f, y + .1f, 1.1f}, 0xdfe9ff, .75f, .5f)->hidden(); s.lamp({.9f, y + .6f, -1.3f}, 0xffffff, 1.7f, .25f)->hidden(); s.sky.top = V(.55f, .57f, .60f); s.sky.side = V(.42f, .43f, .45f); s.sky.ground = V(.30f); s.air.haze = 0; s.film.bloom = .04f; s.film.vignette = .1f; }
