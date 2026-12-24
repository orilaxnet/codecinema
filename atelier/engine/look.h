// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// look.h - camera, lamps, sky, air, film: the plain numbers a scene sets.
#pragma once
#include "mesh.h"
struct Cam { V eye{0, 1, 3}, at; float hfov = 38 /*degrees across*/, roll = 0, lens = 0 /*radius of the opening, metres*/, focus = 0 /*metres, 0 = at*/; int shot = 0; // shot: a new number at every cut
  Cam open(float r, float f = 0) const { Cam c = *this; c.lens = r; c.focus = f; return c; } Cam cut(int n) const { Cam c = *this; c.shot = n; return c; } };
inline Cam look(V eye, V at, float hfov = 38) { Cam c; c.eye = eye; c.at = at; c.hfov = hfov; return c; }
inline Cam mix(const Cam& a, const Cam& b, float t) { Cam c = a; c.eye = mix(a.eye, b.eye, t); c.at = mix(a.at, b.at, t); c.hfov = mix(a.hfov, b.hfov, t); c.roll = mix(a.roll, b.roll, t); c.lens = mix(a.lens, b.lens, t); c.focus = mix(a.focus > 0 ? a.focus : len(a.at - a.eye), b.focus > 0 ? b.focus : len(b.at - b.eye), t); return c; }
struct Lamp { V dir /*towards a sun*/, col; float soft = .0047f; bool sun = true; V pos, aim; float radius = .02f, in = -2, out = -3, power = 1; bool varies = false, bulb = true;
  Lamp& shade(V towards, float degrees) { aim = norm(towards); in = cosf(degrees * .5f * PI / 180); out = cosf(min(179.f, degrees * .62f) * PI / 180); return *this; } // a cone; without it the lamp shines all round
  Lamp& dims() { varies = true; return *this; }       // power will change in at(t): its stored light is kept apart
  Lamp& hidden() { bulb = false; return *this; }      // no glowing ball to be seen
  bool reach(V p, float u, float v, V& d, float& far, V& E) const { if (sun) { d = dir; far = 1e30f; E = col * power; return power > 0; } if (power <= 0) return false; V c = pos - p; float l = len(c); V n = c / l, a, b; basis(n, a, b); float r = sqrtf(u) * radius, t = v * 2 * PI; V q = c + a * (r * cosf(t)) + b * (r * sinf(t)); float ql = len(q); d = q / ql; far = max(ql * .02f, ql - radius * 1.1f); float k = in > -1.5f ? sstep(out, in, -dot(n, aim)) : 1; E = col * (k * power / max(l * l, radius * radius)); return k > 0; } };
struct Sky { V top, side, ground; float clouds = 0; V sun{0, 1, 0}, glow; V at(V d) const { if (d.y < 0) return mix(side, ground, sstep(0, -.12f, d.y)); float h = powf(1 - d.y, 4.f); V c = mix(top, side, h); float s = max(0.f, dot(d, sun)); c += glow * (powf(s, 6.f) * .22f + powf(s, 60.f) * .5f); if (clouds > 0 && d.y > .01f) { V p = d * (1.f / (d.y + .12f)); float n = fbm(V(p.x * .9f, 3.3f, p.z * .9f), 6, .55f), k = sstep(.62f - .3f * clouds, .86f - .3f * clouds, n) * sstep(.01f, .16f, d.y); c = mix(c, (V(1.f) + glow * (.10f + .3f * powf(s, 4.f))) * (lum(side) * (1.35f - .7f * sstep(.55f, .95f, n))), k); } return c; } };
struct Air { float haze = .004f /*part of the light lost per metre*/; V colour{.95f, .9f, .82f}; float dust = 1 /*thickness of raised dust*/, forward = .55f; int steps = 48; };
struct FilmLook { float exposure = 1, bloom = .10f, vignette = .25f, contrast = 1.0f; V tint{1}; };
