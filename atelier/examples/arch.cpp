// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE.
// arch.cpp - outdoors in sun and sky: the key stone of an old arch is pulled out with a rope and the arch comes down.
#include "../engine/engine.h"
const int N = 13; const float R0 = 1.75f, R1 = 2.40f, DEEP = 1.0f, Y0 = 2.25f; // stones, inner and outer radius, depth, height of the springing
static float land(float x, float z) { float r = sqrtf(x * x + z * z), far = sstep(25, 160, r); return .55f * sstep(3.5f, 14, r) * (fbm(V(x * .12f, 1, z * .12f), 4) - .35f) * 2 + .035f * (fbm(V(x * 1.7f, 5, z * 1.7f), 3) - .5f) + far * (30 * fbm(V(x * .010f + 3, 2, z * .010f), 5) - 7) + (z > 8 ? -.02f * (z - 8) : 0); }
static Mesh hewn(Mesh m, float amount = .02f) { finish(m); refine(m, .09f); vector<V> k = m.n; for (V& p : m.p) p += noise3(p * 2.3f) * amount + noise3(p * 9.f) * (amount * .5f) + noise3(p * 31.f) * (amount * .2f); finish(m, 40); return m; } // uneven, but neighbours still fit: the noise belongs to the place
static Mesh wedge(int i) { Outline o; float a0 = PI * i / N, a1 = PI * (i + 1) / N; for (int k = 0; k <= 4; k++) { float a = mix(a0, a1, k / 4.f); o.push_back({-R1 * cosf(a), Y0 + R1 * sinf(a)}); } for (int k = 4; k >= 0; k--) { float a = mix(a0, a1, k / 4.f); o.push_back({-R0 * cosf(a), Y0 + R0 * sinf(a)}); } return hewn(extrude(o, DEEP, .018f)); }
static Mesh tuft(int seed, float tall) { Mesh m; Rng r(seed); for (int b = 0; b < 18; b++) { float a = r.f(0, 6.28f), h = tall * r.f(.5f, 1), w = .007f, lean = h * r.f(.15f, .8f); V d(cosf(a), 0, sinf(a)), s(-d.z, 0, d.x), o = d * r.f(0, .05f); int k = 0; for (int j = 0; j <= 3; j++) { float u = j / 3.f; V p = o + d * (lean * u * u) + V(0, h * u * (1 - .25f * u), 0); int c = m.add(p - s * (w * (1.05f - u))); m.add(p + s * (w * (1.05f - u))); if (j) m.quad(k, k + 1, c + 1, c); k = c; } } m.twoside = true; return m; }
struct Arch : Scene {
  Rubble* arch; Thing* rope; const int key = N / 2; const float pull = 1.0f, out = 2.15f; // seconds
  void build() override {
    subject = 3; detail = .16f; space({-7, -.4f, -6}, {7, 6.5f, 8}); daylight({-.62f, .50f, .58f}, .45f); air.dust = 2.2f;
    Mat rock = stone(0xa39070), fresh = broken(0xcdbd9e); Mat ground = earth(0x6b5c3e).look([](Surf& s, float px) { float far = len(V(s.ref.x, 0, s.ref.z)), n = fbm(s.ref * .55f, 5), tuft = noise(V(s.ref.x * 38, 0, s.ref.z * 38)) * clampf(1 - px * 20);
      float g = sstep(.42f, .60f, n + .16f * sstep(2.5f, 9, far) + .10f * (tuft - .5f)); s.alb = mix(s.alb, mix(hex(0x465024), hex(0x7a6f3e), fbm(s.ref * .9f + V(7), 4)) * (.55f + .7f * tuft + .25f * clampf(px * 20)), g); s.n = norm(s.n + V(tuft - .5f, 0, noise(V(s.ref.z * 38, 3, s.ref.x * 38)) - .5f) * (g * .7f)); });
    still(field(44, 44, .22f, land).fine(.4f), ground); Mesh hills = field(900, 900, 9, [](float x, float z) { return fabsf(x) < 21 && fabsf(z) < 21 ? land(x, z) - 1.5f : land(x, z); }); still(hills.fine(20), ground);
    for (float s : {-1.f, 1.f}) for (int k = 0; k < 4; k++) { float h = Y0 / 4, w = k == 3 ? 1.02f : .84f + .05f * h01(k, int(s) + 5); still(hewn(box({w, h - .008f, DEEP + (k == 3 ? .14f : .04f)}, .022f).to(V(s * 2.08f, h * (k + .5f), 0)), .028f).tinted(V(.88f + .24f * h01(k, int(s) + 9))), rock); }
    vector<Mesh> st; for (int i = 0; i < N; i++) st.push_back(wedge(i).tinted(V(.85f + .28f * h01(i, 3), .85f + .26f * h01(i, 3), .85f + .22f * h01(i, 3)))); arch = stones(st, rock, fresh, 7, .05f); arch->strength = 4.2f; arch->density = 2300;
    Rng r(4); for (int i = 0; i < 46; i++) { float a = r.f(0, 6.28f), d = r.f(3.2f, 11), s = i < 9 ? r.f(.4f, .8f) : r.f(.08f, .3f); V p(d * cosf(a), 0, d * sinf(a)); if (p.z > 3 && fabsf(p.x) < 2.2f) continue; p.y = land(p.x, p.z) + s * .14f; still(hewn(rough_box({s * 1.3f, s * .7f, s}, .5f, i), .03f * s).to(X{qaxis(r.ball(), r.f(0, .5f)) * qaxis({0, 1, 0}, r.f(0, 6)), p}), rock); }
    // grass and pebbles: one mesh each at many places
    Mat grass = plain(0x6f7a34, .7f).look([](Surf& s, float) { s.alb = mix(s.alb, hex(0xa8955a), .75f * sstep(.45f, .7f, fbm(s.p * .8f, 3))) * (.35f + 3.2f * clampf(s.ref.y, 0, .25f)); });
    for (int k = 0; k < 5; k++) { vector<X> at; for (int i = 0; i < 1700; i++) { float a = r.f(0, 6.28f), d = 1 + 13 * sqrtf(r.f()); V p(d * cosf(a), 0, d * sinf(a)); if (fbm(p * .55f, 5) + .16f * sstep(2.5f, 9, d) < .50f + .1f * r.f(-1, 1)) continue; p.y = land(p.x, p.z) - .01f; at.push_back(shift(p) * turnY(r.f(0, 6))); } scatter(tuft(k + 1, .08f + .04f * k), grass, at); }
    for (int k = 0; k < 4; k++) { vector<X> at; for (int i = 0; i < 130; i++) { V p(r.f(-6, 6), 0, r.f(-4, 7)); p.y = land(p.x, p.z) + .004f; at.push_back(shift(p) * turnY(r.f(0, 6))); } scatter(rough_box(V(.07f, .035f, .055f) * (.5f + .3f * k), .8f, k + 1), rock, at); }
    rope = moving(sweep({{0, 0, 0}, {0, .1f, 0}, {0, 9, 0}}, .017f, .017f, 8), cloth(0xa88b5c)); }
  void step(float t, float) override {
    if (t > pull && t < out) arch->drive(key, V(0, 0, mix(.25f, 1.5f, prog(t, pull, out))));
    for (int i = 0; i < N; i++) if (i != key && now(out - .12f + .075f * abs(i - key))) arch->let_go(i, V(i < key ? .05f : -.05f, 0, 0)); }
  void at(float t) override {
    V hook = arch->body[key].x.at({0, 0, DEEP * .5f}); rope->pose = aim(hook, V(1.6f, 2.2f, 12) - hook, {0, 0, 1}); rope->show = t < out + .1f; mark("key stone", arch->body[key].x.p);
    cam = mix(look({3.1f, 1.45f, 8.6f}, {0, 2.25f, 0}, 34), look({2.1f, 1.25f, 7.6f}, {0, 1.85f, 0}, 34), ease(t / 5)).open(.006f); } };
int main(int c, char** v) { Film f(c, v); f.add<Arch>(0, f.end(6), "arch"); return f.run(); }
