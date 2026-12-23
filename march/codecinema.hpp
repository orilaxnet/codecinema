// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 orilaxnet. See LICENSE and NOTICE.
// CodeCinema / march: a CPU ray marcher for short 3D films, as one header.
//
// A film's scene.cpp includes this file and writes ONE function:
//     void scene(codecinema::Shot& s, float t)     // called once a frame: camera, light, ground, objects at time t
//     int main(int c, char** v) { return codecinema::run(c, v); }
// The engine then marches the objects, lights them and develops the picture like film: edge anti-aliasing, depth of
// field, motion blur (worked out by itself from the scene 1/60 s earlier), bloom, tone curve and grain.
//
// Units: metres, y up, seconds, angles in radians (the lens in degrees). Colours: 0xRRGGBB in materials (as the eye
// sees them), linear `vec` in lights. Command line:
//     scene FRAME_FROM FRAME_TO WIDTH HEIGHT FPS OUTDIR [SAMPLES]   -> OUTDIR/f00000.ppm ...
// Same frame, same bytes, with any CODECINEMA_THREADS. How to use every part: MANUAL.md.
//
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#ifdef __clang__
#pragma float_control(precise, off)
#endif

namespace codecinema {

// =====================================================================================================
// 1. Numbers and vectors
// =====================================================================================================
constexpr float PI = 3.14159265f;

struct vec {
    float x = 0, y = 0, z = 0;
    vec() = default;
    constexpr vec(float a, float b, float c) : x(a), y(b), z(c) {}
};
inline vec operator+(vec a, vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec operator-(vec a, vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec operator-(vec a) { return {-a.x, -a.y, -a.z}; }
inline vec operator*(vec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline vec operator*(float s, vec a) { return a * s; }
inline vec operator*(vec a, vec b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec operator/(vec a, float s) { return a * (1 / s); }
inline vec& operator+=(vec& a, vec b) { return a = a + b; }
inline float mn(float a, float b) { return a < b ? a : b; }
inline float mx(float a, float b) { return a > b ? a : b; }
inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float dot(vec a, vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(vec a) { return std::sqrt(dot(a, a)); }
inline vec unit(vec a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : vec{0, 1, 0}; }
inline vec cross(vec a, vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline vec mix(vec a, vec b, float t) { return a + (b - a) * t; }
// 0 below a, 1 above b, smooth between (a may be the larger one: then it falls)
inline float smooth(float a, float b, float x) { float t = clamp01((x - a) / (b - a)); return t * t * (3 - 2 * t); }

// ---- time: how far a move has come ----
inline float prog(double t, double a, double b) { return clamp01(float((t - a) / (b - a))); }  // straight 0..1
inline float ease(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }                      // slow in and out
inline float easeOut(float p) { p = 1 - clamp01(p); return 1 - p * p * p; }                     // fast, then settles
inline float easeIn(float p) { p = clamp01(p); return p * p * p; }                              // a fall
inline float bump01(float p) { return p <= 0 || p >= 1 ? 0 : std::sin(p * PI); }                // up and back down
inline float settle(float t, float freq = 3, float damp = 4) { return t <= 0 ? 0 : 1 - std::exp(-damp * t) * std::cos(2 * PI * freq * t); }  // overshoot and rest

// sRGB 0xRRGGBB -> linear light
inline vec rgb(unsigned c) {
    auto g = [](float u) { return std::pow(u, 2.2f); };
    return {g(((c >> 16) & 255) / 255.f), g(((c >> 8) & 255) / 255.f), g((c & 255) / 255.f)};
}

// ---- frames: an origin and three axes ----
struct Frame {
    vec o;                                   // where the local origin stands in the world
    vec x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};  // the local axes in the world
    vec in(vec p) const { p = p - o; return {dot(x, p), dot(y, p), dot(z, p)}; }  // world point -> local
    vec out(vec q) const { return o + x * q.x + y * q.y + z * q.z; }              // local point -> world
    vec dirIn(vec d) const { return {dot(x, d), dot(y, d), dot(z, d)}; }
    vec dirOut(vec d) const { return x * d.x + y * d.y + z * d.z; }
};
inline vec rotX(vec p, float a) { float c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
inline vec rotY(vec p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z}; }
inline vec rotZ(vec p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }
inline Frame at(vec o) { Frame f; f.o = o; return f; }
// at o, turned about x, then y, then z
inline Frame at(vec o, float ax, float ay, float az = 0) {
    auto g = [&](vec v) { return rotZ(rotY(rotX(v, ax), ay), az); };
    return {o, g({1, 0, 0}), g({0, 1, 0}), g({0, 0, 1})};
}
// at o with the local y axis along `up` and the local z axis as near to `face` as it can be
inline Frame aim(vec o, vec up, vec face = {0, 0, 1}) {
    vec y = unit(up), x = cross(y, face);
    if (len(x) < 1e-4f) x = cross(y, {1, 0, 0});
    x = unit(x);
    return {o, x, y, cross(x, y)};
}

// ---- noise: value noise on whole numbers, the same on every machine ----
inline uint32_t hashBits(int x, int y, int z) {
    uint32_t h = uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ uint32_t(z) * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline float hash(int x, int y = 0, int z = 0) { return (hashBits(x, y, z) & 0xffffff) * (1.f / 16777216.f); }  // 0..1
inline float rnd(int i, int k = 0) { return hash(i, k, 77); }                                                   // the k-th random number of thing i
inline float noise(vec p) {  // smooth 0..1, one lump per unit
    float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    int x = int(fx), y = int(fy), z = int(fz);
    float a = p.x - fx, b = p.y - fy, c = p.z - fz;
    a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
    float lo = mix(mix(hash(x, y, z), hash(x + 1, y, z), a), mix(hash(x, y + 1, z), hash(x + 1, y + 1, z), a), b);
    float hi = mix(mix(hash(x, y, z + 1), hash(x + 1, y, z + 1), a), mix(hash(x, y + 1, z + 1), hash(x + 1, y + 1, z + 1), a), b);
    return mix(lo, hi, c);
}
inline float fbm(vec p) { return .55f * noise(p) + .28f * noise(p * 2.03f + vec{7, 3, 1}) + .17f * noise(p * 4.1f + vec{1, 9, 4}); }  // three octaves, 0..1
inline float noise2(float x, float y, int seed = 0) {
    float fx = std::floor(x), fy = std::floor(y);
    int X = int(fx), Y = int(fy);
    float a = x - fx, b = y - fy;
    a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b);
    return mix(mix(hash(X, Y, seed), hash(X + 1, Y, seed), a), mix(hash(X, Y + 1, seed), hash(X + 1, Y + 1, seed), a), b);
}
inline float fbm2(float x, float y, int seed, int octaves) {
    float a = .5f, r = 0, w = 0;
    for (int i = 0; i < octaves; i++) {
        r += a * noise2(x, y, seed + i); w += a;
        float X = .8f * x - .6f * y; y = .6f * x + .8f * y;
        x = X * 2.03f + 11; y = y * 2.03f + 5; a *= .5f;
    }
    return r / w;
}
// distance to the nearest border of flat random cells, one cell per unit: cracks, dry mud, cobbles
inline float cells(float x, float y, int seed = 0) {
    int X = int(std::floor(x)), Y = int(std::floor(y));
    float a = 9, b = 9;
    for (int j = -1; j < 2; j++)
        for (int i = -1; i < 2; i++) {
            uint32_t h = hashBits(X + i, Y + j, seed);
            float dx = X + i + (h & 4095) / 4095.f - x, dy = Y + j + ((h >> 12) & 4095) / 4095.f - y, d = dx * dx + dy * dy;
            if (d < a) { b = a; a = d; } else if (d < b) b = d;
        }
    return std::sqrt(b) - std::sqrt(a);
}
// a slow unsteady wander -1..1; k picks an independent one (hand-held camera, gusts)
inline float wander(float t, int k = 0) { return (noise({t, k * 7.3f + .5f, .5f}) - .5f) * 2; }

// =====================================================================================================
// 2. Shapes: signed distances in metres (negative inside)
// =====================================================================================================
inline float sphere(vec p, float r) { return len(p) - r; }
inline float box(vec p, vec half) {
    vec q{std::fabs(p.x) - half.x, std::fabs(p.y) - half.y, std::fabs(p.z) - half.z};
    return len({mx(q.x, 0), mx(q.y, 0), mx(q.z, 0)}) + mn(mx(q.x, mx(q.y, q.z)), 0);
}
inline float roundBox(vec p, vec half, float r) { return box(p, half - vec{r, r, r}) - r; }
inline float bar(vec p, vec a, vec b, float ra, float rb) {  // a round bar from a to b, tapering
    vec u = p - a, v = b - a;
    float h = clamp01(dot(u, v) / mx(dot(v, v), 1e-12f));
    return len(u - v * h) - mix(ra, rb, h);
}
inline float bar(vec p, vec a, vec b, float r) { return bar(p, a, b, r, r); }
inline float cylY(vec p, float r, float halfH) {
    float a = std::sqrt(p.x * p.x + p.z * p.z) - r, b = std::fabs(p.y) - halfH, A = mx(a, 0), B = mx(b, 0);
    return mn(mx(a, b), 0) + std::sqrt(A * A + B * B);
}
inline float torusY(vec p, float R, float r) { float q = std::sqrt(p.x * p.x + p.z * p.z) - R; return std::sqrt(q * q + p.y * p.y) - r; }
inline float ellipsoid(vec p, vec r) {
    vec a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z};
    float k = len(a);
    return k * (k - 1) / (len(b) + 1e-6f);
}
// smooth joins: k = how wide the fillet is, metres
inline float smin(float a, float b, float k) { float h = mx(k - std::fabs(a - b), 0) / k; return mn(a, b) - h * h * k * .25f; }
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
inline float carve(float a, float hole) { return mx(a, -hole); }  // a with a hole in it
// repeat: x folded into cells of width w round 0, for floors, windows, ties; n limits it to -n..n cells
inline float repeat(float x, float w) { return x - w * std::round(x / w); }
inline float repeat(float x, float w, float n) { return x - w * clampf(std::round(x / w), -n, n); }
// p in the frame of a member that runs from a to b: y along it from its middle, z towards `face`
struct Member { vec q; float half; };
inline Member along(vec p, vec a, vec b, vec face = {0, 0, 1}) { Frame f = aim((a + b) * .5f, b - a, face); return {f.in(p), len(b - a) * .5f}; }

// =====================================================================================================
// 3. Materials: what a scene writes; section 7 turns them into colour, bump and shine
// =====================================================================================================
struct Surf;                                            // see section 7
typedef void (*Paint)(Surf& s, vec p, vec n, float px);  // your own marks on a surface: p, n local, px = metres per pixel there

enum Kind : unsigned char {
    PLAIN, CONCRETE, STEEL, PAINTED, IRON, GLASS, WINDOW, WATER, WOOD, STONE, BRICK, PLASTER, CLOTH, SKIN, FACE, EYE, HAIR, GLOVE,
    LEATHER, FLAKING, SOIL, LAYERS, PAPER, GLOW, CLAY, TILES, HATCH, GRASS, ASPHALT, CITY, MUD
};
struct Mat {
    Kind kind = PLAIN;
    unsigned c = 0xb4b4b4, c2 = 0;  // main colour, second colour (rust, mortar, under-paint)
    float rough = .6f;              // 0 mirror .. 1 chalk
    float wear = .3f;               // 0 new .. 1 ruined: stains, rust, chips, cracks
    float size = 1;                 // the size of its grain: 1 = life size; .1 for a model ten times too small
    float glow = 0;                 // GLOW: strength
    Paint paint = nullptr;
    const void* who = nullptr;      // the hand or person it belongs to (set by the engine)
    unsigned char part = 0;
    Mat worn(float w) const { Mat m = *this; m.wear = w; return m; }
    Mat sized(float k) const { Mat m = *this; m.size = k; return m; }
    Mat with(Paint f) const { Mat m = *this; m.paint = f; return m; }
};
constexpr Mat mat(Kind k, unsigned c, unsigned c2, float rough, float wear) { Mat m; m.kind = k; m.c = c; m.c2 = c2; m.rough = rough; m.wear = wear; return m; }
constexpr Mat plain(unsigned c, float rough = .6f) { return mat(PLAIN, c, 0, rough, 0); }
constexpr Mat concrete(unsigned c = 0xa9a59b, float wear = .35f) { return mat(CONCRETE, c, 0, .86f, wear); }
constexpr Mat steel(unsigned c = 0xb4b8bc, float rough = .3f) { return mat(STEEL, c, 0x6a4a30, rough, .2f); }                   // bare, bright
constexpr Mat paintedSteel(unsigned c = 0x8c3b2a, float wear = .3f) { return mat(PAINTED, c, 0x5c3420, .42f, wear); }           // paint, chips, rust
constexpr Mat iron(unsigned c = 0x2a2c30) { return mat(IRON, c, 0, .42f, .3f); }                                                // cast, dark
constexpr Mat glass(unsigned tint = 0xdfeeee) { return mat(GLASS, tint, 0, .05f, 0); }                                          // seen through
constexpr Mat window(unsigned c = 0x2c3a44) { return mat(WINDOW, c, 0, .08f, 0); }                                              // a dark pane that mirrors the sky
constexpr Mat water(unsigned c = 0x1d3a40) { return mat(WATER, c, 0, .06f, .4f); }                                              // wear = how rough the sea is
constexpr Mat wood(unsigned dark = 0x4a2c1a, unsigned light = 0x9a6a40) { return mat(WOOD, dark, light, .45f, .3f); }           // grain along local x
constexpr Mat stone(unsigned c = 0x9a9184) { return mat(STONE, c, 0, .85f, .4f); }
constexpr Mat brick(unsigned c = 0x97543c, unsigned mortar = 0xa89a86) { return mat(BRICK, c, mortar, .85f, .4f); }
constexpr Mat plaster(unsigned c = 0xb9a988, float wear = .3f) { return mat(PLASTER, c, 0x97644a, .85f, wear); }                // wear > .5: falls off the brick
constexpr Mat cloth(unsigned c = 0x44566f) { return mat(CLOTH, c, 0, .92f, .3f); }
constexpr Mat skin(unsigned c = 0xdba183) { return mat(SKIN, c, 0, .5f, .2f); }
constexpr Mat rubber(unsigned c = 0x1f648c) { return mat(GLOVE, c, 0, .32f, 0); }
constexpr Mat leather(unsigned c = 0x1d1b1a) { return mat(LEATHER, c, 0, .42f, .3f); }
constexpr Mat flakingPaint(unsigned c, unsigned under = 0xb9ad94, float wear = .5f) { return mat(FLAKING, c, under, .6f, wear); }
constexpr Mat soil(unsigned c = 0x6b5138) { return mat(SOIL, c, 0, .95f, .3f); }
constexpr Mat mud(unsigned c = 0x7a6f5e, float wet = .7f) { return mat(MUD, c, 0, 1 - .75f * wet, wet); }                         // wet paste, clay, fresh mortar: it glistens
constexpr Mat paper(unsigned c = 0xe9e2cf) { return mat(PAPER, c, 0, .9f, .2f); }
constexpr Mat clay(unsigned c = 0x8a5333) { return mat(CLAY, c, 0, .28f, .3f); }                                                // glazed, thrown on a wheel
constexpr Mat tiles(unsigned c = 0x9a6044, unsigned grout = 0x4a3a2c) { return mat(TILES, c, grout, .42f, .3f); }               // 32 cm floor tiles
constexpr Mat hatch(unsigned c = 0xd9c9a8, unsigned line = 0x5a4a38) { return mat(HATCH, c, line, .9f, 0); }                    // the face of a sectional cut
constexpr Mat glowing(unsigned c = 0xff6a13, float strength = 1.25f) { Mat m = mat(GLOW, c, 0, 1, 0); m.glow = strength; return m; }  // unlit accent: arrows, load path
constexpr Mat grass(unsigned dark = 0x596038, unsigned light = 0xb0a472) { return mat(GRASS, dark, light, .9f, .3f); }          // ground only; wear = frost
constexpr Mat asphalt(unsigned c = 0x4a4a4b) { return mat(ASPHALT, c, 0, .85f, .4f); }
constexpr Mat city(unsigned roofs = 0x8d877d) { return mat(CITY, roofs, 0x4d4d4e, .9f, .3f); }                                  // ground only: blocks seen from high up

// what one distance query collects: the nearest surface so far
struct Map {
    float d = 1e9f;
    Mat m;
    bool far = false;  // the nearest thing is only the edge of an object's bound, not a surface
    void add(float dist, const Mat& mat_) { if (dist < d) { d = dist; m = mat_; far = false; } }
    void skip(float dist) { if (dist < d) { d = dist; far = true; } }  // "nothing here for dist metres" (your own inner bound)
};

// =====================================================================================================
// 4. The shot: everything a scene sets, once a frame
// =====================================================================================================
struct Camera {
    vec eye{0, 1.6f, 6}, look{0, 1, 0};
    float lens = 40;       // vertical field of view, degrees: 20 long lens, 40 normal, 60 wide
    float focus = 0;       // metres to the sharp plane; 0 = the point looked at
    float aperture = 0;    // lens opening, metres: 0 all sharp; .012 people, .003 hands, .0 buildings
    float roll = 0;        // radians
    float shake = 0;       // metres of hand-held wander at the point looked at
    float raise = .10f;    // lifts the subject above the middle of the frame (labels sit below)
};
struct Light {
    vec key = unit({.38f, .40f, -.83f});  // towards the main light
    vec keyColour{2.75f, 2.25f, 1.68f};
    vec rim{0, 1, 0}, rimColour{0, 0, 0};  // a second light behind the subject, no shadow: draws its edge
    vec top{.45f, .52f, .62f}, bottom{.22f, .23f, .20f};  // soft fill from above and from below (the bounce)
    float hardness = 12;                   // shadow edge: 5 very soft, 12 sun behind haze, 30 hard sun
    float reach = 0;                       // how far shadows are looked for, metres; 0 = by itself
    vec poolAt{0, 0, 0}; float pool = 0;   // a pool of light of this radius round poolAt, dark outside (0 = everywhere)
    float windows = 0;                     // > 0: the key light comes through tall windows this far apart, metres (round poolAt)
};
struct Lamp { vec p, colour; float reach; };  // a small extra light, no shadow; at `reach` metres it has halved
struct Air {
    vec zenith{.20f, .30f, .46f}, horizon{.60f, .66f, .72f}, haze{.62f, .66f, .70f};
    float fog = .0011f;       // share of the picture lost to haze per metre
    float clouds = .6f;       // 0 clear .. 1 overcast
    float cloudTime = 0;      // lets the clouds drift: set it to t
    float treeLine = 1;       // a line of bare trees on the horizon, 0..1
    float skyline = 0;        // a town on the horizon, 0..1
    float fade = 0;           // > 0: the floor melts into the backdrop from .9 to 2.7 times this many metres away
    bool room = false;        // no sky: a soft backdrop from low to high with a glow
    vec low{.03f, .024f, .02f}, high{.10f, .075f, .055f}, glowAt{.35f, .15f, -1}, glow{.35f, .23f, .13f};
    float glowTight = 12;
};
struct Film {
    float exposure = .62f, bloom = .40f, vignette = .55f, grain = .018f, saturation = .87f, motionBlur = 1;
};
// where an object can be, in its own frame: a ball or a block. Rays that miss it never ask it anything.
struct Bound { vec c, half; float r; };
inline Bound ball(vec c, float r) { return {c, {}, r}; }
inline Bound block(vec c, vec half) { return {c, half, 0}; }
struct Object {
    Frame f;
    Bound b;
    std::function<void(Map&, vec)> fn;
    bool shadow = true;
    Object& noShadow() { shadow = false; return *this; }
};
struct Dot { vec p; float r; vec colour; float alpha; bool light; };  // a soft round speck; light: adds, else covers
struct Tree { vec p; float h; };  // a flat picture of a bare tree: keep it 50 m away or more

struct Shot {
    float t = 0;
    int cut = 0;             // the number of the camera shot: change it at every cut (no blur across a cut)
    Camera cam;
    Light light;
    Air air;
    Film film;
    std::vector<Lamp> lamps;
    std::vector<Object> objects;  // at most 64
    std::vector<Dot> dots;
    std::vector<Tree> trees;
    bool hasGround = true;
    float groundY = 0;
    Mat ground = grass();
    float grassHeight = .115f;
    vec wind{-1, 0, .25f};    // which way it blows
    float gust = 1;           // 0 calm .. 1 gusts running through the grass
    float section = 1e9f;     // the ground is cut away in front of z = section: soil layers show below
    Mat below = mat(LAYERS, 0x6b5138, 0, .95f, .4f);
    float detail = 0;         // the size of the small things that matter, metres; 0 = eye-to-subject distance / 6

    // An object: a frame, a bound in that frame, and its shapes. fn(m, p): p is LOCAL, so textures and motion blur
    // follow the frame. Capture by value ([=]).
    Object& add(Frame f, Bound b, std::function<void(Map&, vec)> fn) { objects.push_back({f, b, std::move(fn), true}); return objects.back(); }
    void lamp(vec p, vec colour, float reach) { lamps.push_back({p, colour, reach}); }
    void dot(vec p, float r, vec colour, float alpha, bool light_ = false) { dots.push_back({p, r, colour, alpha, light_}); }
    void room(vec low, vec high) { air.room = true; air.low = low; air.high = high; }
};

// ---- light presets: start from one, then move single values ----
// thin sun through broken cloud, an English field in winter
inline void hazySun(Shot& s) { s.light = Light(); s.air = Air(); s.film = Film(); s.air.cloudTime = s.t; }
// clear blue noon-ish sky, hard sun
inline void clearSky(Shot& s) {
    hazySun(s);
    s.light.key = unit({.45f, .62f, .55f}); s.light.keyColour = {3.1f, 2.75f, 2.2f}; s.light.hardness = 22;
    s.light.top = {.34f, .44f, .62f}; s.light.bottom = {.24f, .22f, .18f};
    s.air.zenith = {.10f, .24f, .52f}; s.air.horizon = {.55f, .68f, .82f}; s.air.haze = {.58f, .68f, .78f}; s.air.clouds = .30f; s.air.fog = .0004f;
}
// low warm sun, long shadows, blue shade
inline void lowSun(Shot& s) {
    hazySun(s);
    s.light.key = unit({-.72f, .30f, .48f}); s.light.keyColour = {3.7f, 2.35f, 1.25f}; s.light.hardness = 16;
    s.light.top = {.30f, .36f, .50f}; s.light.bottom = {.20f, .16f, .13f};
    s.air.zenith = {.16f, .25f, .44f}; s.air.horizon = {.92f, .66f, .46f}; s.air.haze = {.78f, .62f, .50f}; s.air.clouds = .42f;
}
// no sun, a white lid of cloud: flat, honest, for diagrams
inline void overcast(Shot& s) {
    hazySun(s);
    s.light.key = unit({.3f, .85f, .4f}); s.light.keyColour = {1.0f, 1.0f, 1.0f}; s.light.hardness = 4;
    s.light.top = {.80f, .85f, .92f}; s.light.bottom = {.30f, .30f, .28f};
    s.air.zenith = {.46f, .50f, .55f}; s.air.horizon = {.70f, .73f, .76f}; s.air.haze = {.68f, .71f, .74f}; s.air.clouds = .95f;
}
// a warm soft box and a cool rim light on a dark table
inline void warmStudio(Shot& s) {
    s.light = Light(); s.air = Air(); s.film = Film();
    s.light.key = unit({-.45f, .75f, .50f}); s.light.keyColour = {3.13f, 2.71f, 2.14f}; s.light.hardness = 9;
    s.light.rim = unit({.65f, .30f, -.70f}); s.light.rimColour = {2.2f, 2.3f, 2.5f};
    s.light.top = {.384f, .432f, .496f}; s.light.bottom = {.144f, .112f, .096f};
    s.air.room = true; s.air.fog = 0; s.air.fade = -1;  // -1: the distance to the subject
    s.film = {.47f, .42f, .75f, .016f, 1, 1};
}
// daylight from a high side window into an old room
inline void oldRoom(Shot& s) {
    warmStudio(s);
    s.light.key = unit({-.72f, .58f, .36f}); s.light.keyColour = {4.45f, 3.85f, 3.0f}; s.light.hardness = 10; s.light.windows = 3.2f; s.light.poolAt = {0, 2, 0};
    s.light.rim = unit({.5f, .4f, .6f}); s.light.rimColour = {.35f, .33f, .30f};
    s.light.top = {.32f, .37f, .48f}; s.light.bottom = {.21f, .15f, .10f};
    s.air.fade = 0; s.air.low = {.10f, .08f, .06f}; s.air.high = {.22f, .18f, .14f}; s.air.glow = {0, 0, 0};
}

// ---- camera moves ----
inline Camera look(vec eye, vec at_, float lens = 40, float aperture = 0) { Camera c; c.eye = eye; c.look = at_; c.lens = lens; c.aperture = aperture; return c; }
inline Camera orbit(vec centre, float r, float h, float a, float lens = 40) { return look(centre + vec{r * std::sin(a), h, r * std::cos(a)}, centre, lens); }
inline Camera move(const Camera& a, const Camera& b, float p) {  // from a to b, slow in and out
    p = ease(p);
    Camera c = a;
    c.eye = mix(a.eye, b.eye, p); c.look = mix(a.look, b.look, p); c.lens = mix(a.lens, b.lens, p); c.roll = mix(a.roll, b.roll, p);
    c.aperture = mix(a.aperture, b.aperture, p); c.shake = mix(a.shake, b.shake, p);
    float fa = a.focus > 0 ? a.focus : len(a.look - a.eye), fb = b.focus > 0 ? b.focus : len(b.look - b.eye);
    c.focus = a.focus > 0 || b.focus > 0 ? mix(fa, fb, p) : 0;
    return c;
}

}  // namespace codecinema

void scene(codecinema::Shot& s, float t);  // <- the scene you write

namespace codecinema {

// =====================================================================================================
// 5. Marching: which objects a ray meets, the nearest surface, shadow and occlusion
// =====================================================================================================
inline const Shot* G = nullptr;  // the frame being drawn; read only while threads run
typedef uint64_t Mask;           // one bit per object

struct Hit { float d = 1e9f; Mat m; bool far = false; int obj = -1; };
struct Pass { bool shadow = false, noGlass = false; };

inline float boundDist(const Bound& b, vec q) { return b.r > 0 ? len(q - b.c) - b.r : box(q - b.c, b.half); }
inline float boundSize(const Bound& b) { return b.r > 0 ? b.r : mx(b.half.x, mx(b.half.y, b.half.z)); }

inline Hit query(vec p, Mask mask, Pass pass = {}) {
    Hit h;
    for (; mask; mask &= mask - 1) {
        int i = __builtin_ctzll(mask);
        const Object& o = G->objects[i];
        vec q = o.f.in(p);
        float b = boundDist(o.b, q), edge = .04f * boundSize(o.b);
        if (b >= h.d) continue;  // something nearer is already known
        if (b > edge) { if (b < h.d) { h.d = b; h.far = true; h.obj = i; } continue; }
        Map m;
        o.fn(m, q);
        if (m.d < h.d) {
            if (!m.far && ((pass.shadow && m.m.kind == GLOW) || ((pass.shadow || pass.noGlass) && m.m.kind == GLASS))) {  // lights and panes do not stop this ray
                float step = mx(std::fabs(m.d), G->detail * .03f);
                if (step < h.d) { h.d = step; h.far = true; h.obj = i; }
                continue;
            }
            h.d = m.d; h.m = m.m; h.far = m.far; h.obj = i;
        }
    }
    return h;
}

// the objects a ray can meet, and where it enters the first and leaves the last of them
inline Mask meets(vec o, vec d, float& from, float& to, bool shadow = false) {
    Mask m = 0;
    from = 1e9f; to = 0;
    for (size_t i = 0; i < G->objects.size() && i < 64; i++) {
        const Object& ob = G->objects[i];
        if (shadow && !ob.shadow) continue;
        vec O = ob.f.in(o) - ob.b.c, D = ob.f.dirIn(d);
        float a, z;
        if (ob.b.r > 0) {
            float B = dot(O, D), q = B * B - dot(O, O) + ob.b.r * ob.b.r;
            if (q <= 0) continue;
            q = std::sqrt(q); a = -B - q; z = -B + q;
        } else {
            a = -1e9f; z = 1e9f;
            auto slab = [&](float x, float dx, float H) {
                if (std::fabs(dx) < 1e-7f) { if (std::fabs(x) > H) z = -1e9f; return; }
                float u = (-H - x) / dx, w = (H - x) / dx;
                if (u > w) std::swap(u, w);
                a = mx(a, u); z = mn(z, w);
            };
            slab(O.x, D.x, ob.b.half.x); slab(O.y, D.y, ob.b.half.y); slab(O.z, D.z, ob.b.half.z);
            if (a > z) continue;
        }
        if (z <= 0) continue;
        m |= Mask(1) << i; from = mn(from, mx(a, 0)); to = mx(to, z);
    }
    return m;
}
inline Mask near_(vec p, float reach) {  // the objects within reach of a point
    Mask m = 0;
    for (size_t i = 0; i < G->objects.size() && i < 64; i++) if (boundDist(G->objects[i].b, G->objects[i].f.in(p)) < reach) m |= Mask(1) << i;
    return m;
}

inline bool march(vec o, vec d, float from, float to, Mask mask, float& s, Hit& h, Pass pass = {}) {
    s = from;
    for (int i = 0; i < 190 && s < to; i++) {
        h = query(o + d * s, mask, pass);
        if (h.d < .0004f * G->detail + .0002f * s) {
            if (!h.far) return true;
            s += .01f * G->detail + .0005f * s;
            continue;
        }
        s += h.d * .93f;
    }
    return false;
}
inline vec normalAt(vec p, float e, Mask mask, Pass pass = {}) {
    vec a{e, -e, -e}, b{-e, -e, e}, c{-e, e, -e}, d{e, e, e};
    return unit(a * query(p + a, mask, pass).d + b * query(p + b, mask, pass).d + c * query(p + c, mask, pass).d + d * query(p + d, mask, pass).d);
}
// 0 in shadow .. 1 lit. Penumbra from the closest pass of the ray (Aaltonen); bounds are not occluders.
inline float shadow(vec p, vec l) {
    float a, b, k = G->detail, r = 1, ph = 1e9f;
    Mask mask = meets(p, l, a, b, true);
    if (!mask) return 1;
    if (G->light.reach > 0) b = mn(b, G->light.reach);
    float s = mx(a, .025f * k);
    for (int i = 0; i < 64 && s < b; i++) {
        Hit q = query(p + l * s, mask, {true, false});
        if (q.far) ph = 1e9f;
        else {
            if (q.d < .0006f * k) return 0;
            float y = q.d * q.d / (2 * ph);
            if (y >= q.d) y = 0;
            r = mn(r, G->light.hardness * std::sqrt(q.d * q.d - y * y) / mx(1e-5f, s - y));
            if (r < .02f) return 0;
            ph = q.d;
        }
        s += clampf(q.d * .92f, .012f * k + .004f * s, 6 * k);
    }
    r = clamp01(r);
    return r * r * (3 - 2 * r);
}
// 1 open .. 0 closed in: dark joints and contact shadows. wide = how far it looks, in details
inline float occlusion(vec p, vec n, float wide = 1) {
    float o = 0, w = 1, k = G->detail * wide;
    Mask mask = near_(p, .56f * k);
    bool floor = G->hasGround && p.z < G->section;
    if (!mask && !floor) return 1;
    for (int i = 1; i < 5; i++) {
        float h = .035f * i * i * k;
        vec q = p + n * h;
        float d = query(q, mask).d;
        if (floor) d = mn(d, mx(q.y - G->groundY, 0));
        o += w * mx(h - d, 0) / h; w *= .62f;
    }
    return clamp01(1 - .55f * o);
}

// =====================================================================================================
// 6. Sky and backdrop
// =====================================================================================================
inline vec skyBase(vec d) {
    const Air& k = G->air;
    vec c = mix(k.horizon, k.zenith, std::pow(clamp01(d.y * 1.5f + .02f), .62f));
    float s = mx(dot(d, G->light.key), 0), s2 = s * s, s8 = s2 * s2 * s2 * s2;
    return c + G->light.keyColour * (.05f * s2 * s2 + .10f * s8 * s8);
}
inline float cloudAt(float x, float z) {
    float c = G->air.clouds, b = fbm2(x, z, 3, 5), big = noise2(x * .33f + 4, z * .33f, 9);
    return smooth(1 - c - .12f, 1 - c + .30f, b * .72f + big * .36f);
}
// what a ray sees that meets nothing
inline vec skyColour(vec d) {
    const Air& k = G->air;
    const Light& L = G->light;
    if (k.room) {
        vec c = mix(k.low, k.high, clamp01(d.y * 1.4f + .5f));
        return c + k.glow * std::pow(mx(dot(d, unit(k.glowAt)), 0), k.glowTight);
    }
    vec c = skyBase(d);
    float s = mx(dot(d, L.key), 0), dy = mx(d.y, 0) + .045f;
    float X = G->cam.eye.x * .0012f + d.x / dy * .62f + k.cloudTime * .055f, Z = G->cam.eye.z * .0012f + d.z / dy * .62f, a = k.clouds > 0 ? cloudAt(X, Z) : 0;
    if (a > .003f) {
        float thick = cloudAt(X + L.key.x * .13f, Z + L.key.z * .13f), lit = clamp01(.95f - .75f * thick + .25f * (1 - a));
        vec dark = k.zenith * .62f + k.horizon * .22f, bright = L.keyColour * .30f + k.horizon * .52f, w = mix(dark, bright, lit);
        w += L.keyColour * (std::pow(s, 6.f) * .35f * (1 - a * .7f));
        c = mix(c, w, a * (.35f + .65f * smooth(-.01f, .10f, d.y)) * .94f);
    }
    if (s > .999f) c += L.keyColour * (6 * smooth(.9993f, .9998f, s) * (1 - a));
    c = mix(c, k.haze, .86f * std::exp(-mx(d.y, 0) * 17));
    float az = std::atan2(d.z, d.x);
    if (k.treeLine > 0 && d.y < .07f && d.y > -.02f) {  // bare trees and a hedge far away
        float b = fbm2(az * 26 + G->cam.eye.x * .003f, 1.7f, 21, 4), top = .004f + .030f * b * b * 1.6f;
        float twig = noise2(az * 900, d.y * 700, 5) * .5f + noise2(az * 330, d.y * 260, 6) * .5f;
        vec w = mix(vec{.055f, .050f, .042f}, k.haze, .42f);
        float hedge = .003f + .010f * fbm2(az * 60, 3.3f, 25, 3);
        w = mix(w, mix(vec{.05f, .055f, .035f}, k.haze, .25f), smooth(0, .003f, hedge - d.y));
        c = mix(c, w, smooth(0, .010f, top - d.y + .010f * (twig - .55f)) * .92f * k.treeLine);
    }
    if (k.skyline > 0 && d.y < .22f && d.y > -.02f)  // three rows of buildings in the haze, the far ones first
        for (int row = 2; row >= 0; row--) {
            float u = az * (16 + 9 * row) + row * 3.7f; int i = int(std::floor(u)); float f = u - i;
            float h = (.018f + .085f * std::pow(hash(i, row, 31), 2.6f)) * (1.05f - .22f * row), w = .30f + .19f * hash(i, row, 32);
            if (std::fabs(f - .5f) > w) { h *= .35f; }
            if (d.y > h) continue;
            bool sunny = std::fabs(f - .5f) < w && (f - .5f) * (L.key.x * -d.z + L.key.z * d.x) > -.1f * w;
            vec wall = mix(vec{.10f, .10f, .11f}, vec{.30f, .27f, .24f}, hash(i, row, 33)) * (sunny ? 1.25f : .8f);
            float floors = std::fabs(repeat(d.y, .0042f)) / .0021f, bays = std::fabs(repeat(f, .06f)) / .03f;
            wall = wall * (1 - .28f * smooth(.35f, .6f, floors) * smooth(.25f, .5f, bays));
            c = mix(c, mix(wall, k.haze, .56f + .15f * row + (.44f - .15f * row) * smooth(.022f, -.004f, d.y)), k.skyline * smooth(0, .0012f, h - d.y));
        }
    return c;
}
// what a shiny surface of this roughness mirrors when no real reflection is traced
inline vec mirrored(vec d, float rough) {
    const Light& L = G->light;
    if (!G->air.room) return d.y > 0 ? skyBase(d) : mix(G->air.haze, vec{.17f, .17f, .11f}, clamp01(-d.y * 3 + .3f));
    vec c = mix(L.bottom, L.top, clamp01(d.y * .5f + .5f)) * .625f;
    float w = .05f + rough * .5f;
    c += L.keyColour * (smooth(.86f - w, .93f + w * .1f, dot(d, L.key)) * 1.1f / (1 + rough * 4));       // the soft box
    c += L.rimColour * (smooth(.80f - w, .92f, dot(d, L.rim)) * .9f / (1 + rough * 4));
    return c;
}

// =====================================================================================================
// 7. Hands. Built in centimetres in their own frame: y along the fingers, z out of the palm, wrist at the origin
// =====================================================================================================
struct Fingers { float curl[4]; float thumb, splay; };  // curl of index..little: 0 straight, .35 at rest, 1 closed
constexpr Fingers OPEN{{.08f, .06f, .08f, .12f}, .10f, .09f};
constexpr Fingers REST{{.35f, .36f, .37f, .39f}, .55f, .06f};
constexpr Fingers CUP{{.62f, .60f, .62f, .70f}, .45f, .06f};       // under a round thing about 6 cm across
constexpr Fingers PRESS{{.36f, .34f, .37f, .44f}, .75f, .03f};     // the pads of two fingers push down
constexpr Fingers POINT{{.05f, 1.05f, 1.10f, 1.15f}, .95f, .02f};
constexpr Fingers PINCH{{.80f, .88f, .98f, 1.05f}, .95f, .02f};    // thumb against the index finger

struct Hand {
    Frame f;                                                   // place and turn it here
    vec a[24], b[24]; float ra[24], rb[24]; int n = 0;         // its bones, as tapering bars
    vec midOf[5]; float ballOf[5];                             // a ball round every finger, for speed
    vec tip[5], back[5], tdir[5];                              // finger tips, the way the nail looks, the way it points; 4 = thumb
    float forearm = 26;                                        // cm of arm behind the wrist
    float sleeve = 0;                                          // cm of bare wrist before a sleeve; 0 = no sleeve
    bool glove = false;
};
inline Hand buildHand(const Fingers& g, bool right) {
    Hand h;
    const vec fwd{0, 1, 0}, palm{0, 0, 1}, x{right ? 1.f : -1.f, 0, 0};  // x: towards the thumb
    static const float off[4] = {2.75f, .95f, -.9f, -2.6f}, knuckle[4] = {8.6f, 9.0f, 8.6f, 7.7f};
    static const float bone[4][3] = {{4.1f, 2.6f, 1.9f}, {4.6f, 3.f, 2.f}, {4.3f, 2.8f, 2.f}, {3.3f, 2.f, 1.7f}}, thick[4] = {1.02f, 1.05f, 1.0f, .88f};
    auto put = [&](vec a, vec b, float ra, float rb) { h.a[h.n] = a; h.b[h.n] = b; h.ra[h.n] = ra; h.rb[h.n] = rb; h.n++; };
    vec base[4];
    for (int i = 0; i < 4; i++) {  // the back of the hand: four bars that melt together
        base[i] = fwd * knuckle[i] + x * off[i] - palm * (.1f * std::fabs(off[i]));
        put(x * (off[i] * .55f), base[i], 1.7f, 1.35f);
    }
    vec thumbRoot = fwd * 2.2f + x * 2.2f + palm * .5f;
    put(x * .8f + palm * .2f, thumbRoot, 1.7f, 1.7f);
    for (int i = 0; i < 4; i++) {
        float bend = .12f + g.curl[i] * .8f;
        vec p = base[i], d{};
        for (int k = 0; k < 3; k++) {
            d = unit(fwd * std::cos(bend) + palm * std::sin(bend) + x * (g.splay * off[i]));
            vec q = p + d * bone[i][k];
            put(p, q, thick[i] * (1 - .1f * k), thick[i] * (.92f - .11f * k));
            p = q; bend += g.curl[i] * (k ? .75f : 1.15f);
        }
        float last = bend - g.curl[i] * .75f;
        h.tip[i] = p; h.tdir[i] = d; h.back[i] = unit(fwd * std::sin(last) - palm * std::cos(last));
    }
    vec p = thumbRoot, d = unit(fwd * .75f + x * .75f + palm * (.25f + .4f * g.thumb)), q = p + d * 3.6f;
    put(p, q, 1.6f, 1.12f); p = q;
    d = unit(fwd + x * (.45f - .55f * g.thumb) + palm * (.2f + .8f * g.thumb)); q = p + d * 3.1f; put(p, q, 1.12f, 1.02f); p = q;
    d = unit(fwd + x * (.25f - .8f * g.thumb) + palm * (.15f + .7f * g.thumb)); q = p + d * 2.1f; put(p, q, 1.02f, .85f);
    h.tip[4] = q; h.tdir[4] = d; h.back[4] = unit(cross(d, cross(x + palm * -.6f, d)));
    for (int i = 0; i < 5; i++) {
        int s = 5 + i * 3; float r = 0;
        h.midOf[i] = (h.a[s] + h.b[s + 2] + h.b[s] + h.b[s + 1]) * .25f;
        for (int k = 0; k < 3; k++) r = mx(r, mx(len(h.a[s + k] - h.midOf[i]) + h.ra[s + k], len(h.b[s + k] - h.midOf[i]) + h.rb[s + k]));
        h.ballOf[i] = r;
    }
    return h;
}
inline float handDist(const Hand& h, vec p) {  // p and the answer in centimetres
    float arm = bar(p, {0, -h.forearm, 0}, {0, -.5f, 0}, h.forearm > 8 ? 3.4f : 3.0f, 2.5f), ball_ = len(p - vec{0, 7, 0}) - 13.5f;
    if (ball_ > 40) return mn(arm, ball_);
    float d = 1e9f, f = 1e9f;
    for (int i = 0; i < 5; i++) d = smin(d, bar(p, h.a[i], h.b[i], h.ra[i], h.rb[i]), 1.1f);
    for (int i = 0; i < 5; i++) {
        float b = len(p - h.midOf[i]) - h.ballOf[i];
        if (b > 6) { f = mn(f, b); continue; }
        int s = 5 + i * 3;
        float k = bar(p, h.a[s], h.b[s], h.ra[s], h.rb[s]);
        k = smin(k, bar(p, h.a[s + 1], h.b[s + 1], h.ra[s + 1], h.rb[s + 1]), .35f);
        f = mn(f, smin(k, bar(p, h.a[s + 2], h.b[s + 2], h.ra[s + 2], h.rb[s + 2]), .3f));
    }
    d = smin(smin(d, f, .7f), arm, 1.4f);
    if (h.glove) {  // the cuff of the glove, its rolled edge, a few creases at the wrist
        float al = p.y + 3.2f, rad = std::sqrt(p.x * p.x + p.z * p.z);
        float cuff = mx(std::fabs(rad - 3.05f + .13f * al) - .12f, std::fabs(al) - 3.f), roll = std::sqrt((al + 3) * (al + 3) + (rad - 3.45f) * (rad - 3.45f)) - .22f;
        d = mn(d, mn(cuff, roll));
        d -= .05f * std::sin(al * 3.f) * smooth(1.5f, -1.f, al - 3) * smooth(1.f, 0.f, std::fabs(d));
    }
    return d;
}
// The three ways to place a hand. `fingers`: where they point; `palm`: where the palm looks.
inline Hand handAt(vec wrist, vec fingers, vec palm, Fingers g, bool right = true) { Hand h = buildHand(g, right); h.f = aim(wrist, fingers, palm); return h; }
inline Hand handTouching(vec point, vec fingers, vec palm, Fingers g, bool right = true) {  // the tips of index and middle finger land on `point`
    Hand h = handAt({0, 0, 0}, fingers, palm, g, right);
    h.f.o = point - h.f.dirOut((h.tip[0] + h.tip[1]) * .005f);
    return h;
}
inline Hand handGripping(vec point, vec barDir, vec fingers, float radius, bool right = true) {  // closed round a bar (a tool, a rail) of this radius, metres
    vec b = unit(barDir), fw = unit(fingers - b * dot(fingers, b)), palm = right ? cross(b, fw) : cross(fw, b);
    float r = radius * 100, k = mix(1.12f, .84f, clamp01((r - 1) / 1.6f));
    Hand h = handAt({0, 0, 0}, fw, palm, {{k, k * 1.02f, k * 1.03f, k * 1.05f}, .98f, .01f}, right);
    h.f.o = point - fw * .099f - palm * ((1.5f + r * .8f) * .01f);
    return h;
}
// Puts the hand in the shot. m: skin() or rubber(); with a sleeve material the arm goes into a sleeve.
inline void addHand(Shot& s, Hand h, Mat m = skin(), Mat sleeve = Mat{}, float bareWrist = 6) {
    h.glove = m.kind == GLOVE;
    bool dressed = sleeve.kind == CLOTH;
    if (dressed) { h.sleeve = bareWrist; h.forearm = mx(h.forearm, 34); }
    float half = (h.forearm + 24) * .005f;
    s.add(h.f, ball({0, .20f - half, 0}, half + .03f), [=](Map& map, vec p) {
        Mat skin_ = m; skin_.who = &h;
        vec q = p * 100;
        map.add(handDist(h, q) * .0092f, skin_);
        if (h.sleeve > 0) {
            float al = -q.y - h.sleeve, ang = std::atan2(q.z, q.x);
            float r = 4.3f + .05f * al + .22f * std::sin(al * 1.1f + 2 * std::sin(ang * 2)) * smooth(0, 3, al) + .12f * std::sin(ang * 5 + al * .3f);
            float d = std::sqrt(q.x * q.x + q.z * q.z) - r;
            d = smax(d, -al, .5f);
            map.add(d * .0075f, sleeve);
        }
    });
}

// =====================================================================================================
// 8. People. In their own frame: feet at the origin, y up, z forward; [0] left side, [1] right side
// =====================================================================================================
// the joint between two bones: from a to b, bending towards hint (b comes nearer when it is out of reach)
inline vec bend(vec a, vec& b, float l1, float l2, vec hint) {
    vec v = b - a; float d = len(v), m = (l1 + l2) * .995f;
    if (d > m) { b = a + v * (m / d); v = b - a; d = m; }
    vec e = v * (1 / d);
    float x = (d * d + l1 * l1 - l2 * l2) / (2 * d), h = std::sqrt(mx(0, l1 * l1 - x * x));
    return a + e * x + unit(hint - e * dot(hint, e)) * h;
}
struct Pose {
    vec pelvis{0, .90f, 0}, chest{0, 1.26f, 0}, neck{0, 1.40f, 0}, head{0, 1.545f, .02f}, face{0, -.12f, 1}, crown{0, 1, 0};
    vec shoulder[2], hand[2], elbow[2], hip[2], knee[2], foot[2], toe[2];  // elbow, knee: the side they bend to
    vec palm[2], fingersTo[2];
    Fingers fingers[2] = {REST, REST};
    float mouth = 0, blink = 0;   // 0..1
};
inline Pose walking(float phase, float lean = 0, float stride = 1) {  // phase in radians: 2*PI = two steps, about 1.3 m
    Pose j; float up = stride * .025f * std::cos(phase * 2);
    auto W = [&](float right, float y, float fwd) { return vec{-right, y, fwd}; };
    j.pelvis = W(0, .90f + up, 0); j.chest = W(0, 1.26f + up, .36f * lean); j.neck = W(0, 1.40f + up, .50f * lean);
    j.head = W(0, 1.545f + up, .62f * lean + .02f); j.crown = unit({0, 1, lean * .3f});
    for (int k = 0; k < 2; k++) {
        float g = k ? 1.f : -1.f, ph = phase + (k ? 0.f : PI), sw = stride * std::sin(ph), lift = stride * mx(0, std::cos(ph)) * .13f;
        j.shoulder[k] = W(.165f * g, 1.34f + up, .40f * lean); j.hand[k] = W(.25f * g, .88f + .05f * std::fabs(sw), .40f * lean - .22f * sw + .06f);
        j.elbow[k] = W(.20f * g, 0, -.5f); j.hip[k] = W(.085f * g, .88f + up, 0); j.foot[k] = W(.09f * g, .10f + lift, .33f * sw);
        j.knee[k] = W(.02f * g, 0, .6f); j.toe[k] = j.foot[k] + vec{0, -(.045f - .05f * sw), .15f};
        j.palm[k] = W(-g, 0, 0); j.fingersTo[k] = unit({0, -1, .25f});
    }
    return j;
}
inline Pose standing(float lean = 0) { return walking(0, lean, 0); }
// an arm goes to a point (person's frame); the hand arrives at it with the palm looking `palm`
inline void reach(Pose& j, int side, vec point, vec palm = {0, -1, 0}, vec fingers = {0, 0, 1}, Fingers g = REST) {
    j.hand[side] = point; j.palm[side] = palm; j.fingersTo[side] = fingers; j.fingers[side] = g;
}
inline void lookAt(Pose& j, vec point) { j.face = unit(point - j.head); }  // person's frame
inline Pose sitting(float seat = .45f) {  // on a seat of this height, hands on the thighs
    Pose j = standing(); float drop = .90f - (seat + .10f);
    for (vec* v : {&j.pelvis, &j.chest, &j.neck, &j.head, &j.shoulder[0], &j.shoulder[1], &j.hip[0], &j.hip[1]}) v->y -= drop;
    for (int k = 0; k < 2; k++) {
        float x = k ? -1.f : 1.f;
        j.foot[k] = {.11f * x, .10f, .43f}; j.toe[k] = j.foot[k] + vec{.02f * x, -.045f, .15f}; j.knee[k] = {.15f * x, 1, .5f};
        reach(j, k, {.12f * x, seat + .20f, .30f}, {0, -1, 0}, {-.2f * x, -.1f, 1});
        j.elbow[k] = {.5f * x, -.2f, -.4f};
    }
    return j;
}
enum Hat { SHORT_HAIR, LONG_HAIR, HEADSCARF, HARDHAT, BERET };
struct Clothes {
    Mat top = cloth(0x44566f), legs = cloth(0x44566f), boots = leather(), skin_ = skin(), hair = mat(HAIR, 0x4a2c18, 0, .5f, 0), hat = cloth(0xa8402a), belt = leather(0x6a563c);
    Hat head = SHORT_HAIR;
    bool robe = false, hasBelt = true, gloves = false;
};
struct Person {
    Pose j; Clothes w;
    vec elbow[2], knee[2];
    Hand hand[2];
    vec headX, headUp;
};
inline float faceDist(vec e, float mouth) {  // e: x across, y up, z out of the face; metres
    vec m{std::fabs(e.x), e.y, e.z};
    float f = smin(ellipsoid(e - vec{0, .022f, -.012f}, {.077f, .099f, .098f}), ellipsoid(e - vec{0, -.048f, .022f}, {.056f, .066f, .068f}), .045f);  // skull and jaw
    f = smin(f, ellipsoid(m - vec{.040f, -.022f, .058f}, {.026f, .024f, .024f}), .03f);            // cheekbones
    f = -smin(-f, ellipsoid(m - vec{.033f, .016f, .098f}, {.021f, .014f, .016f}), .018f);          // eye sockets
    f = smin(f, bar(e, {0, .012f, .084f}, {0, -.020f, .101f}, .009f, .0125f), .014f);              // nose
    f = smin(f, ellipsoid(e - vec{0, -.053f, .080f}, {.023f, .012f, .014f}), .012f);               // lips
    f = smin(f, ellipsoid(e - vec{0, -.088f, .066f}, {.022f, .017f, .018f}), .02f);                // chin
    f = smin(f, ellipsoid(m - vec{.080f, .000f, -.010f}, {.010f, .030f, .018f}), .008f);           // ears
    if (mouth > 0) f = mx(f, -ellipsoid(e - vec{0, -.055f, .098f}, {.014f, .009f * mouth, .02f}));
    return f;
}
inline void mapHead(Map& h, const Person& P, vec p) {
    vec u = p - P.j.head;
    float far_ = len(u) - .24f;
    if (far_ > .08f) { h.skip(far_); return; }
    vec e{dot(u, P.headX), dot(u, P.headUp), dot(u, P.j.face)}, m{std::fabs(e.x), e.y, e.z};
    Mat sk = P.w.skin_, eye = sk, hair = P.w.hair; sk.kind = FACE; eye.kind = EYE; sk.who = eye.who = &P;
    h.add(faceDist(e, P.j.mouth) * .9f, sk);
    h.add(ellipsoid(m - vec{.033f, .013f, .076f}, {.0155f, .0125f, .014f}), eye);
    if (P.j.blink > .5f) h.add(ellipsoid(m - vec{.033f, .013f, .078f}, {.0165f, .0135f, .0142f}), sk);
    // hair: a cap cut away from the face, a fringe, sides
    float low = P.w.head == LONG_HAIR ? .15f : .075f;
    float ha = mx(ellipsoid(e - vec{0, .022f, -.022f}, {.089f, .106f, .103f}), e.z - .040f - .35f * mx(e.y, 0));
    if (P.w.head == LONG_HAIR) ha = smin(ha, mx(ellipsoid(e - vec{0, -.05f, -.045f}, {.092f, .13f, .062f}), e.z - .02f), .03f);
    ha = mx(ha, -(e.y + low + .2f * e.z));
    ha = smin(ha, ellipsoid(m - vec{.034f, .094f, .062f}, {.036f, .023f, .024f}), .012f);
    ha = smin(ha, ellipsoid(m - vec{.078f, -.035f, -.005f}, {.022f, .046f, .034f}), .02f);
    if (P.w.head == HARDHAT) ha = mx(ha, e.y - .05f);
    ha += .0022f * std::sin(e.y * 260 + m.x * 170 + 40 * e.z);
    h.add(ha * .8f, hair);
    if (P.w.head == HEADSCARF) {
        float sf = mx(ellipsoid(e - vec{0, .036f, -.018f}, {.0965f, .104f, .113f}), -(e.y - .052f - .30f * (e.z - .02f)));
        sf += .002f * std::sin(e.y * 120 - e.z * 90);
        sf = smin(sf, ellipsoid(e - vec{-.016f, .136f, .040f}, {.034f, .021f, .023f}), .012f);
        h.add(smin(sf, ellipsoid(e - vec{.020f, .134f, .044f}, {.030f, .019f, .024f}), .010f) * .82f, P.w.hat);
    } else if (P.w.head == HARDHAT) {  // shell, ridge, brim
        vec q = e - vec{0, .062f, -.012f};
        float shell = mx(ellipsoid(q, {.112f, .100f, .132f}), -q.y), ridge = mx(ellipsoid(q, {.016f, .107f, .137f}), -q.y);
        float brim = mx(ellipsoid(q - vec{0, 0, .022f}, {.118f, .011f, .150f}), -q.y - .008f);
        h.add(smin(smin(shell, ridge, .008f), brim, .008f) * .85f, P.w.hat);
    } else if (P.w.head == BERET) {
        vec b = e - vec{.025f, .095f, -.015f};
        h.add(smin(ellipsoid(b, {.155f, .052f, .145f}), ellipsoid(b - vec{.05f, .015f, -.04f}, {.09f, .048f, .09f}), .04f) * .9f, P.w.hat);
    }
}
inline void mapPerson(Map& h, const Person& P, vec p) {
    const Pose& j = P.j; const Clothes& w = P.w;
    vec up = unit(j.chest - j.pelvis), rt = unit(j.shoulder[1] - j.shoulder[0]), fw = unit(cross(up, rt)); rt = cross(fw, up);
    vec v = p - j.pelvis, q{dot(v, rt), dot(v, up), dot(v, fw)};
    float L = len(j.chest - j.pelvis), ang = std::atan2(q.z, q.x);
    // trunk: a flattened bar, the shoulders, the hips, the chest
    float to = bar(vec{q.x, q.y, q.z * 1.28f}, {0, .02f, 0}, {0, L, 0}, .152f, .150f) * .86f;
    to = smin(to, bar(p, mix(j.shoulder[0], j.shoulder[1], .1f), mix(j.shoulder[1], j.shoulder[0], .1f), .073f), .08f);
    to = smin(to, bar(p, j.hip[0], j.hip[1], .105f), .07f);
    if (q.y > L * .35f) to = smin(to, ellipsoid(q - vec{0, L * .72f, .075f}, {.125f, .085f, .075f}), .05f);
    if (w.hasBelt && !w.robe) h.add(mx(std::fabs(q.y - .10f) - .021f, to - .010f), w.belt);
    float lg = 1e9f;
    if (w.robe) {  // a gown to the ankles, its folds deeper towards the hem
        float k = clamp01((.18f - q.y) / 1.0f), hem = j.pelvis.y - .03f;
        float sk = bar(q, {0, .14f, 0}, {0, -hem + .12f, 0}, .16f, .27f) - k * (.026f * std::sin(ang * 9 + 1.3f * std::sin(q.y * 3)) + .010f * std::sin(ang * 17 + 2));
        lg = mx(sk, -(q.y + hem)) * .8f;
    }
    for (int k = 0; k < 2; k++) {
        if (!w.robe) lg = mn(lg, smin(bar(p, j.hip[k], P.knee[k], .098f, .074f), bar(p, P.knee[k], j.foot[k], .076f, .068f), .03f));
        vec kd = unit(j.foot[k] - P.knee[k]);
        float bt = bar(p, j.foot[k] - kd * .12f, j.foot[k], .062f, .056f);
        h.add(smin(bt, bar(p, j.foot[k] + kd * .035f, j.toe[k], .055f, .044f), .03f), w.boots);
    }
    float am = 1e9f, wide = w.robe ? .012f : 0;
    for (int k = 0; k < 2; k++) am = mn(am, smin(bar(p, j.shoulder[k], P.elbow[k], .068f, .054f + wide), bar(p, P.elbow[k], mix(P.elbow[k], j.hand[k], .965f), .056f + wide, .040f + 2 * wide), .025f));
    float body = smin(smin(to, lg, .05f), am, .035f);
    if (body < .06f) body += (w.robe ? .0006f : .0022f) * std::sin(q.x * 31 + 5 * std::sin(q.y * 17)) * std::sin(q.y * 37 + 3 * std::sin(q.z * 23));  // creases
    h.add(body * .88f, q.y < .095f && am > mn(to, lg) ? w.legs : w.top);
    {   // collar and neck
        vec u = p - (j.neck - up * .035f); float a = dot(u, up), R = len(u - up * a) - .082f, b = mx(std::fabs(a) - .02f, 0);
        h.add(std::sqrt(R * R + b * b) - .014f, w.top);
        h.add(bar(p, j.neck - up * .06f, j.head - P.headUp * .04f, .056f, .052f), w.skin_);
    }
    mapHead(h, P, p);
    for (int k = 0; k < 2; k++) {
        Mat m = w.gloves ? leather(0x8a7a5a) : w.skin_; m.who = &P.hand[k]; m.part = 1;
        float near_hand = len(p - j.hand[k]) - .20f;
        if (near_hand > .05f) h.skip(near_hand); else h.add(handDist(P.hand[k], P.hand[k].f.in(p) * 100) * .0092f, m);
    }
}
// puts a person in the shot: feet at `feet`, looking along `yaw` (0 = +z, PI/2 = +x)
inline void addPerson(Shot& s, vec feet, float yaw, const Pose& pose, const Clothes& clothes = {}, float tall = 1) {
    Person P; P.j = pose; P.w = clothes;
    Pose& j = P.j;
    j.face = unit(j.face); P.headUp = unit(j.crown - j.face * dot(j.crown, j.face)); P.headX = cross(j.face, P.headUp);
    vec c = (j.pelvis + j.chest) * .5f; float R = .3f;
    for (int k = 0; k < 2; k++) {
        P.elbow[k] = bend(j.shoulder[k], j.hand[k], .275f, .255f, j.elbow[k]);
        P.knee[k] = bend(j.hip[k], j.foot[k], .43f, .40f, j.knee[k]);
        P.hand[k] = buildHand(j.fingers[k], k == 1); P.hand[k].forearm = 2;
        P.hand[k].f = aim(j.hand[k], unit(j.fingersTo[k]) + unit(j.hand[k] - P.elbow[k]) * .55f, j.palm[k]);
        R = mx(R, mx(len(j.hand[k] - c) + .20f, mx(len(j.toe[k] - c) + .08f, len(P.elbow[k] - c) + .08f)));
    }
    R = mx(R, len(j.head - c) + .24f);
    Frame f = at(feet, 0, yaw);
    s.add(f, ball(c * tall, R * tall), [=](Map& m, vec p) {
        if (tall == 1) { mapPerson(m, P, p); return; }
        Map n; mapPerson(n, P, p * (1 / tall)); n.d *= tall;
        if (n.far) m.skip(n.d); else m.add(n.d, n.m);
    });
}

// ---- cloth as a thing: distances ----
// a hung cloth in the x-y plane, top edge at y = 0, falling h metres, w wide; folds deepen downwards; blow = metres of swing at the hem
inline float hangingCloth(vec p, float w, float h, float folds = .035f, float t = 0, float blow = 0) {
    float k = clamp01(-p.y / h), a = folds * (.25f + .75f * k);
    float z = a * (std::sin(p.x * 14 + 1.1f * std::sin(p.y * 1.7f) + 2 * noise({p.x * 2, 0, 1})) + .45f * std::sin(p.x * 31 + 2 * std::sin(p.y * 2.3f)));
    z += blow * k * k * (std::sin(t * 2.1f + p.x * .8f - p.y * 1.3f) + .5f * std::sin(t * 3.7f + p.x * 2.1f));
    float hem = .02f * std::sin(p.x * 14 + .5f) * k, sheet = (std::fabs(p.z - z) - .004f) * .62f;
    return mx(sheet, mx(std::fabs(p.x) - w * .5f, mx(p.y, -p.y - h + hem)));
}
// a ribbon (scarf tail, flag, tape) through n points; flat along `up`
inline float ribbon(vec p, const vec* pt, int n, float halfWidth, vec up = {0, 1, 0}) {
    float d = 1e9f;
    for (int k = 0; k + 1 < n; k++) {
        vec ax = pt[k + 1] - pt[k], r = p - (pt[k] + ax * clamp01(dot(p - pt[k], ax) / mx(dot(ax, ax), 1e-6f)));
        vec flat = unit(cross(ax, up)); float th = dot(r, flat), wd = mx(len(r - flat * th) - halfWidth, 0); th = mx(std::fabs(th) - .004f, 0);
        d = mn(d, std::sqrt(wd * wd + th * th) * .8f - .003f);
    }
    return d;
}

// =====================================================================================================
// 9. Surfaces: colour, bump and shine of every material, at a point p with normal n (both in the object's frame)
// =====================================================================================================
struct Surf {
    vec colour{.5f, .5f, .5f};       // linear
    float rough = .6f, shine = .04f; // shine: what it mirrors looking straight at it
    float metal = 0, soft = 0;       // soft: light creeps through the skin (0..1)
    vec under{1, 1, 1};              // the colour of that light
    vec glow;                        // its own light
    float mirror = 0;                // 1: trace a real reflection
};
// push the normal along a height field f (metres up at p): k = height, e = sampling step, metres
template <class T> inline void bump(vec& n, vec p, T f, float e, float k) {
    float a = f(p);
    vec g = vec{f(p + vec{e, 0, 0}) - a, f(p + vec{0, e, 0}) - a, f(p + vec{0, 0, e}) - a} * (k / e);
    n = unit(n - (g - n * dot(g, n)));
}
// flat coordinates on whatever plane the surface lies in: x along it, y up it (or away, on a floor)
inline void flat(vec p, vec n, float& u, float& v) {
    vec a{std::fabs(n.x), std::fabs(n.y), std::fabs(n.z)};
    if (a.y > a.x && a.y > a.z) { u = p.x; v = p.z; } else if (a.x > a.z) { u = p.z; v = p.y; } else { u = p.x; v = p.y; }
}
inline float line2(float x, float y, float ax, float ay, float bx, float by) {  // distance to a stroke, for paint
    float ux = x - ax, uy = y - ay, vx = bx - ax, vy = by - ay, h = clamp01((ux * vx + uy * vy) / mx(vx * vx + vy * vy, 1e-9f));
    return std::hypot(ux - vx * h, uy - vy * h);
}
inline float cracked(float u, float v) {  // how dark a crack runs here, 0..1; about one big cell per 3 units
    float wx = 2.2f * (noise({u * .35f, v * .35f, 1}) - .5f) + .7f * (noise({u * 1.6f, v * 1.6f, 2}) - .5f), wy = 2.2f * (noise({u * .35f, v * .35f, 3}) - .5f) + .7f * (noise({u * 1.6f, v * 1.6f, 4}) - .5f);
    float a = cells((u + wx) * .30f, (v + wy) * .24f, 1), some = noise({u * .5f, v * .5f, 8});
    return smooth(.034f, .004f, a) * smooth(.25f, .55f, some);
}
inline vec woodGrain(vec p, unsigned dark, unsigned light) {  // along x, metres
    float g = fbm({p.x * 1.6f, p.y * 26, p.z * 26 + .9f * noise({p.x * 3, p.y * 4, p.z * 4})}), ring = .5f + .5f * std::sin(g * 34);
    return mix(rgb(dark), rgb(light), .25f * ring + .75f * g) * (.8f + .3f * noise({p.x * 5, p.y * 160, p.z * 160}));
}
inline void paintFace(Surf& m, const Person& P, vec p, bool eye) {
    vec u = p - P.j.head, e{dot(u, P.headX), dot(u, P.headUp), dot(u, P.j.face)};
    float ax = std::fabs(e.x);
    if (eye) {
        float r = std::hypot(ax - .0325f, e.y - .012f);
        m.colour = mix(rgb(0xe6ddd2), rgb(0x3a2a20), smooth(.0072f, .0060f, r));
        m.colour = mix(m.colour, {.01f, .01f, .01f}, smooth(.0036f, .0028f, r)) * (.45f + .55f * smooth(.022f, .013f, e.y));
        m.rough = .15f; m.soft = 0;
        return;
    }
    vec skin_ = m.colour, blush = skin_ * vec{.80f, .42f, .40f};
    m.colour = mix(m.colour, blush, .42f * smooth(.034f, .008f, std::hypot(ax - .046f, e.y + .024f)) + .30f * smooth(.016f, .004f, std::hypot(e.x, e.y + .016f)));
    if (e.z > 0) {
        m.colour = mix(m.colour, skin_ * vec{.52f, .19f, .20f}, .75f * smooth(1.1f, .8f, std::hypot(e.x / .0235f, (e.y + .053f) / .0085f)));  // lips
        if (std::fabs(e.y + .0535f) < .0012f && ax < .021f) m.colour = m.colour * .5f;
        m.colour = mix(m.colour, rgb(P.w.hair.c) * .7f, .85f * smooth(.0048f, .0022f, line2(ax, e.y, .018f, .0372f, .050f, .0352f)));  // brows
        float lash = P.j.blink > .5f ? line2(ax, e.y, .020f, .0065f, .047f, .0065f) : line2(ax, e.y, .019f, .0205f, .049f, .0185f);
        m.colour = mix(m.colour, rgb(0x22140c), .85f * smooth(.0032f, .0014f, lash));
    }
}
inline Surf surface(const Mat& a, vec p0, vec& n, float px0) {
    Surf m;
    const vec c = rgb(a.c), p = p0 / a.size;  // p: metres at the grain's own size
    const float px = px0 / a.size, w = a.wear;
    auto seen = [&](float grain) { return smooth(.9f, .3f, px / grain); };  // a pattern of this size fades out before it flickers
    float u, v; flat(p, n, u, v);
    m.colour = c; m.rough = a.rough;
    switch (a.kind) {
    case CONCRETE: {
        float big = fbm(p * .55f), mid = fbm(p * 3.1f), fine = noise(p * 95);
        m.colour = c * (.66f + .34f * big + .22f * mid) * (1 + .16f * (fine - .5f) * seen(.02f));
        if (std::fabs(n.y) < .6f) {  // board joints of the formwork, tie holes, streaks of rain
            float seam = std::fabs(repeat(v, 1.2f)), hx = repeat(u, 1.2f), hy = repeat(v - .6f, 1.2f), hole = std::hypot(hx, hy);
            m.colour = m.colour * (1 - .30f * smooth(.012f, .003f, seam) * seen(.02f)) * (1 - .6f * smooth(.018f, .012f, hole) * seen(.03f));
            m.colour = m.colour * (1 - (.10f + .45f * w) * smooth(.52f, .80f, noise({u * 2.6f, v * .14f, 4})) * (.5f + .5f * mid));
        }
        float pore = smooth(.80f, .88f, noise(p * 34)) * seen(.03f);
        m.colour = m.colour * (1 - .32f * pore);
        if (w > .4f) m.colour = m.colour * (1 - .85f * cracked(u * 3, v * 3) * smooth(.4f, .8f, w) * seen(.012f));
        bump(n, p, [](vec q) { return fbm(q * 22) + .5f * noise(q * 90); }, .006f, .0035f * seen(.03f));
        break; }
    case STEEL: {
        m.metal = .9f; m.rough = a.rough + .14f * noise(p * 30);
        m.colour = c * (.90f + .16f * noise({u * 6, v * 420, 1}) * seen(.004f));
        float rust = smooth(.95f - .75f * w, 1.05f - .55f * w, fbm(p * 5) + .25f * noise(p * 60));
        m.colour = mix(m.colour, rgb(a.c2) * (.7f + .6f * noise(p * 50)), rust); m.metal *= 1 - rust; m.rough = mix(m.rough, .85f, rust);
        break; }
    case PAINTED: case FLAKING: {  // a coat of paint over something else; it lifts at the edges
        bool steel_ = a.kind == PAINTED;
        float k = steel_ ? 1.f : .7f, f = fbm(p * 6 * k) * .7f + noise(p * 31 * k) * .3f, edge = .92f - .42f * w, off = smooth(edge, edge + .012f, f);
        vec paint_ = c * (.82f + .26f * fbm(p * 1.7f)) * (1 - .25f * w * smooth(.5f, .8f, noise({u * 7, v * .5f, 2})));
        vec below = rgb(a.c2) * (steel_ ? .55f + .9f * noise(p * 45) : .75f + .4f * fbm(p * 11));
        if (steel_) paint_ = mix(paint_, rgb(a.c2), .55f * smooth(edge - .10f, edge, f) * w);  // rust bleeds from under it
        m.colour = mix(paint_, below, off) * (1 - .45f * smooth(edge - .012f, edge, f) * (1 - off) * seen(.006f));
        m.rough = mix(a.rough + .15f * noise(p * 9), .9f, off); m.shine = .05f;
        bump(n, p, [=](vec q) { float g = fbm(q * 6 * k) * .7f + noise(q * 31 * k) * .3f; return -.6f * smooth(edge, edge + .02f, g) + .12f * fbm(q * 14); }, .004f, .004f * seen(.012f));
        break; }
    case IRON:
        m.colour = c * (.7f + .6f * noise(p * 260)); m.shine = .12f;
        bump(n, p, [](vec q) { return noise(q * 420) + fbm(q * 90); }, .0015f, .0007f * seen(.003f));
        break;
    case WINDOW: m.colour = c * (.5f + .3f * noise(p * .4f)); m.shine = .10f; m.mirror = 1; bump(n, p, [](vec q) { return noise(q * .9f); }, .05f, .010f); break;
    case GLASS: m.colour = c * .1f; m.shine = .06f; break;
    case WATER: {
        float t = G->t; m.colour = c; m.shine = .03f; m.mirror = 1;
        float hgt = .012f + .10f * w;
        bump(n, p, [=](vec q) { return .6f * fbm({q.x * .7f + t * .5f, q.z * 1.1f - t * .3f, t * .35f}) + .28f * fbm({q.x * 2.9f - t * .8f, q.z * 3.7f, t * .7f}) + .06f * noise({q.x * 13, q.z * 15 + t * 2, t}); }, .03f + px, hgt * 6 * smooth(6.f, .05f, px));
        break; }
    case WOOD: {
        float board = std::floor(p.z / .14f), f = p.z / .14f - board;
        vec q{p.x + board * 3.7f, p.y, p.z + board * .31f};
        m.colour = woodGrain(q, a.c, a.c2) * (.78f + .35f * rnd(int(board) + 500));
        if (n.y > .8f) m.colour = m.colour * (.25f + .75f * mx(smooth(0, .02f, f) * smooth(1.f, .98f, f), 1 - seen(.01f)));  // joints between boards
        m.rough = a.rough - .05f + .25f * noise(p * 11); m.shine = .05f;
        bump(n, p, [](vec q2) { return fbm({q2.x * 3, q2.y * 60, q2.z * 60}); }, .003f, .0011f * seen(.01f));
        break; }
    case STONE:
        m.colour = c * (.55f + .5f * fbm(p * 1.3f) + .35f * fbm(p * 9)) * (1 - .4f * w * smooth(.5f, .8f, noise({u * 3, v * .3f, 6})));
        if (w > .3f) m.colour = m.colour * (1 - .7f * cracked(u * 2.2f, v * 2.2f) * w * seen(.02f));
        bump(n, p, [](vec q) { return fbm(q * 5) + .35f * fbm(q * 30); }, .01f, .035f * (.4f + w));
        break;
    case BRICK: {
        const float bw = .225f, bh = .075f;
        float row = std::floor(v / bh), x = u / bw + .5f * (int(row) & 1), col = std::floor(x), fx = (x - col) * bw, fy = v - row * bh;
        float joint = mn(mn(fx, bw - fx), mn(fy, bh - fy)), in = mix(smooth(.0035f, .0075f, joint), .9f, 1 - seen(.02f));
        float tone = hash(int(col), int(row), 9);
        vec b = c * (.62f + .6f * tone) * (.72f + .5f * fbm(p * 14)), mortar = rgb(a.c2) * (.7f + .4f * noise(p * 40));
        if (tone > .86f) b = b * .6f;
        m.colour = mix(mortar, b, in) * (1 - .4f * w * smooth(.5f, .8f, fbm(p * .7f)));
        n = unit(n + (vec{noise(p * 60), noise(p * 60 + vec{9, 0, 0}), noise(p * 60 + vec{0, 9, 0})} - vec{.5f, .5f, .5f}) * (.35f * seen(.02f)));
        m.colour = m.colour * mix(.55f, 1.f, mix(smooth(.002f, .009f, joint), 1.f, 1 - seen(.02f)));
        break; }
    case PLASTER: {
        m.colour = c * (.65f + .45f * fbm(p * 1.2f)) * (.92f + .16f * noise(p * 30));
        float gone = smooth(1.02f - .62f * w, 1.05f - .62f * w, fbm(p * 1.6f) * .8f + noise(p * 9) * .2f);
        if (gone > 0) {
            Mat under = brick(a.c2); vec nb = n; Surf b = surface(under, p, nb, px);
            float lip = smooth(.99f - .62f * w, 1.02f - .62f * w, fbm(p * 1.6f) * .8f + noise(p * 9) * .2f) * (1 - gone);
            m.colour = mix(m.colour * (1 - .35f * lip), b.colour * .8f, gone);
        }
        m.colour = m.colour * (1 - .6f * cracked(u * 3, v * 3) * smooth(.15f, .6f, w) * seen(.01f));
        bump(n, p, [=](vec q) { return fbm(q * 7) + .4f * fbm(q * 35) - 3 * smooth(1.02f - .62f * w, 1.06f - .62f * w, fbm(q * 1.6f) * .8f + noise(q * 9) * .2f); }, .008f, .006f);
        break; }
    case CLOTH: {
        float f = fbm(p * 7);
        m.colour = c * (.80f + .32f * f + .12f * noise(p * 120) * seen(.008f)); m.soft = .15f; m.under = {1, 1, 1};
        m.colour = m.colour * (1 + .10f * std::sin(u * 2600) * std::sin(v * 2600) * seen(.0022f));  // the weave, in close-ups
        bump(n, p, [](vec q) { float w = 1.6f * noise(q * 4.f); return noise({q.x * 13 + w, q.y * 6, q.z * 13 + w}) + .22f * noise({q.x * 30, q.y * 19 + 2 * w, q.z * 30}); }, .010f, .022f);
        break; }
    case SKIN: case FACE: case EYE: {
        m.soft = .45f; m.under = {1, .60f, .45f}; m.shine = .035f; m.colour = c * (.86f + .24f * fbm(p * 90) * seen(.01f) + .10f * noise(p * 22));
        if (a.kind != SKIN) { paintFace(m, *(const Person*)a.who, p0, a.kind == EYE); break; }
        if (!a.who) break;
        const Hand& H = *(const Hand*)a.who;
        vec q = (a.part ? H.f.in(p0) : p0) * 100;  // part 1: a hand of a person; a hand on its own already is in its frame
        m.colour = mix(m.colour, c * vec{.95f, .50f, .48f}, .30f * noise(q * .42f));
        for (int i = 0; i < 5; i++) {
            vec t = q - H.tip[i]; float al = dot(t, H.tdir[i]);
            m.colour = mix(m.colour, c * vec{1, .52f, .47f}, .35f * smooth(1.6f, .3f, len(t)));        // blood in the finger tips
            for (int k = 0; k < 3; k++) {  // creases over the joints
                vec jn = H.b[5 + i * 3 + k] - q; float side = dot(jn, H.tdir[i]);
                if (k < 2 && dot(jn, jn) < 1.8f) m.colour = m.colour * (1 - .16f * smooth(.13f, .03f, std::fabs(std::fabs(side) - .12f)) * seen(.0015f));
            }
            vec nail = t - H.back[i] * .55f + H.tdir[i] * .35f; al = dot(nail, H.tdir[i]);
            float r = len(nail - H.tdir[i] * al - H.back[i] * dot(nail, H.back[i])), k = std::hypot(r / .60f, al / .80f);
            if (k < 1.12f && dot(t, H.back[i]) > .1f) { m.colour = mix(mix(c * 1.12f + vec{.05f, .05f, .05f}, rgb(0xf3e2d6), smooth(.45f, .62f, al)), m.colour * .72f, smooth(.95f, 1.05f, k)); m.rough = mix(.24f, .5f, smooth(.95f, 1.05f, k)); }
        }
        bump(n, p, [](vec q2) { return fbm(q2 * 160) + .5f * noise(q2 * 700); }, .0008f, .00045f * seen(.003f));
        break; }
    case HAIR: {
        float s = noise({p.x * 420, p.y * 60, p.z * 420}) * seen(.003f) + .5f * (1 - seen(.003f)), lock = noise({p.x * 70, p.y * 18, p.z * 70});
        m.colour = c * (.45f + .7f * s + .5f * lock); m.rough = .42f; m.shine = .06f;
        bump(n, p, [](vec q) { return noise({q.x * 180, q.y * 26, q.z * 180}); }, .002f, .0022f);
        break; }
    case GLOVE:
        m.colour = c * (.62f + .50f * noise(p * 60)); m.shine = .05f; m.soft = .12f; m.under = {.3f, .7f, 1};
        bump(n, p, [](vec q) { return fbm(q * 110) + .12f * noise(q * 500); }, .0008f, .00055f);
        break;
    case LEATHER:
        m.colour = c * (.75f + .5f * fbm(p * 24)); m.shine = .05f;
        bump(n, p, [](vec q) { return fbm(q * 180); }, .001f, .0009f * seen(.005f));
        break;
    case SOIL:
        m.colour = c * (.55f + .55f * fbm(p * 1.7f) + .35f * fbm(p * 13)); m.colour = mix(m.colour, rgb(0x9a8d78), .45f * smooth(.74f, .82f, noise(p * 47)) * smooth(.4f, .7f, noise(p * 3)) * seen(.02f));
        bump(n, p, [](vec q) { return fbm(q * 4) + .4f * fbm(q * 23); }, .012f, .05f);
        break;
    case LAYERS: {  // the ground in section: topsoil, fill, sand with gravel, clay, rock; y = 0 is the surface
        float y = p.y + .28f * (fbm({p.x * .35f, 0, p.z * .35f}) - .5f) * clamp01(-p.y);
        static const float top[] = {-.35f, -1.8f, -4.6f, -10.5f};
        static const unsigned tone[] = {0x3d2c1d, 0x7a5c3c, 0xb39a66, 0x7d6b5a, 0x6c6b68};
        int k = 0; while (k < 4 && y < top[k]) k++;
        m.colour = rgb(tone[k]) * (.68f + .38f * fbm(p * vec{1.2f, 5, 1.2f}) + .25f * fbm(p * 14));
        float peb = cells(u * (k == 2 ? 6.f : 2.6f), v * (k == 2 ? 7.f : 3.2f), 40 + k), some = noise({u * 1.7f, v * 2.1f, 41.f + k});
        if (k == 2 || k == 1) m.colour = mix(m.colour, mix(rgb(0x8e8678), rgb(0xc9bda4), hash(int(u * 6), int(v * 7), 3)), smooth(.32f, .42f, peb) * smooth(.45f, .62f, some) * .8f);
        if (k == 4) m.colour = m.colour * (1 - .7f * smooth(.05f, .01f, peb));
        if (k == 3) m.colour = m.colour * (.85f + .2f * std::sin(y * 9 + 3 * noise({u * .6f, 0, 2})));
        for (float t : top) m.colour = m.colour * (1 - .35f * smooth(.05f, .0f, std::fabs(y - t)));
        if (k == 0) m.colour = mix(m.colour, rgb(0x5c4a30), smooth(.62f, .8f, noise({u * 30, v * 5, 1})));
        bump(n, p, [](vec q) { return fbm(q * 5) + .4f * fbm(q * 26); }, .012f, .03f);
        break; }
    case MUD: {
        float f = fbm(p * 31), damp = w * smooth(.25f, .6f, noise(p * 70) + .3f * w);
        m.colour = c * (.50f + .75f * f) * (1 - .30f * damp); m.rough = mix(.92f, .20f, damp); m.shine = .05f;
        bump(n, p, [](vec q) { return fbm(q * 90) + .6f * fbm(q * 300); }, .0009f, .0026f * seen(.006f));
        break; }
    case PAPER: m.colour = c * (.90f + .12f * fbm(p * 40)); m.soft = .3f; bump(n, p, [](vec q) { return fbm(q * 60); }, .002f, .0008f); break;
    case GLOW: m.glow = c * a.glow; m.colour = {}; break;
    case CLAY: {
        m.colour = c * (.55f + .75f * fbm(p * 40)); m.rough = a.rough; m.shine = .055f;
        bump(n, p, [](vec q) { return .5f * std::sin(q.y * 700) + fbm(q * 190); }, .0006f, .0007f * seen(.004f));
        break; }
    case TILES: {
        const float T = .32f; float X = p.x / T, Z = v / T; if (std::fabs(n.y) <= .6f) X = u / T;
        int i = int(std::floor(X)), k = int(std::floor(Z)); float fx = X - i, fz = Z - k, g = mn(mn(fx, 1 - fx), mn(fz, 1 - fz));
        m.colour = c * (.72f + .5f * hash(i, k, 3)) * (.75f + .4f * fbm(p * 4)) * (1 - .3f * w * noise(p * 1.3f));
        m.colour = mix(rgb(a.c2), m.colour, mix(smooth(.012f, .032f, g), .93f, 1 - seen(.03f)));
        m.rough = a.rough + .2f * noise(p * 5); m.shine = .05f;
        break; }
    case HATCH: {
        float s = std::fabs(repeat(u + v, .16f)) * .7071f;
        m.colour = mix(rgb(a.c2), c * (.9f + .15f * fbm(p * 9)), mix(smooth(.005f, .010f, s), .88f, 1 - seen(.03f))); m.rough = .95f;
        break; }
    case ASPHALT:
        m.colour = c * (.7f + .4f * fbm(p * .8f) + .25f * (noise(p * 110) - .5f) * seen(.02f)) * (1 - .55f * cracked(u * 1.3f, v * 1.3f) * w * seen(.02f));
        bump(n, p, [](vec q) { return noise(q * 120); }, .003f, .003f * seen(.02f));
        break;
    case CITY: {  // blocks 90 x 60 m, streets, flat roofs of many greys, parks, tiny shadows
        float X = p.x / 90, Z = p.z / 60; int i = int(std::floor(X)), k = int(std::floor(Z));
        float fx = (X - i) * 90, fz = (Z - k) * 60, street = mn(mn(fx, 90 - fx), mn(fz, 60 - fz));
        float bx = fx / 15, bz = fz / 20; int bi = int(bx) + i * 6, bk = int(bz) + k * 3;
        float lot = mn(mn(bx - int(bx), 1 - bx + int(bx)) * 15, mn(bz - int(bz), 1 - bz + int(bz)) * 20), tone = hash(bi, bk, 51);
        vec roof = mix(c * .55f, c * 1.45f, tone); if (tone > .8f) roof = mix(roof, rgb(0x8a5340), .6f);
        if (hash(i, k, 52) > .86f) roof = mix(rgb(0x3e4a2c), rgb(0x667045), fbm(p * .2f));
        else roof = roof * (1 - .55f * smooth(2.6f, 1.2f, lot)) * (1 - .5f * smooth(.45f, .7f, hash(int(fx / 4) + i * 50, int(fz / 4) + k * 50, 53) * noise(p * .3f) * 1.6f));
        m.colour = mix(rgb(a.c2), roof, smooth(5.5f, 7.5f, street)) * (.85f + .3f * fbm2(p.x * .004f, p.z * .004f, 54, 3));
        break; }
    default: m.colour = c * (.94f + .1f * fbm(p * 12)); break;
    }
    if (a.paint) a.paint(m, p0, n, px0);
    return m;
}

// =====================================================================================================
// 10. Light on a surface; one ray; the ground
// =====================================================================================================
inline vec lit(const Surf& m, vec n, vec v, float sh, float oc, const vec* seen) {
    const Light& L = G->light;
    float nl = dot(n, L.key), wrap = .35f * m.soft, dif = clamp01((nl + wrap) / (1 + wrap)), nv = clamp01(dot(n, v));
    vec bleed = mix(vec{1, 1, 1}, m.under, mx(0, 1 - std::fabs(nl) * 2.2f) * m.soft);  // the edge of the shadow turns to the colour underneath
    vec c = m.colour * (L.keyColour * (dif * sh) * bleed + mix(L.bottom, L.top, n.y * .5f + .5f) * oc + L.rimColour * (mx(dot(n, L.rim), 0) * .55f * (.3f + .7f * oc)));
    if (m.soft > 0) c += m.colour * m.under * L.rimColour * ((mx(dot(-n, L.rim), 0) * .25f + std::pow(1 - nv, 3.f) * .5f * mx(dot(-v, L.rim), 0)) * m.soft * oc);
    c = c * (1 - m.metal);
    // the highlight (GGX) and what the surface mirrors
    float a = mx(m.rough * m.rough, .01f), a2 = a * a, nh = mx(dot(n, unit(L.key + v)), 0), d = nh * nh * (a2 - 1) + 1, D = mn(a2 / (PI * d * d), 24);
    float fres = m.shine + (1 - m.shine) * std::pow(1 - nv, 5.f) * (1 - m.rough * .75f), k = mix(fres, .8f, m.metal);
    vec tint = mix(vec{1, 1, 1}, m.colour, m.metal);
    c += L.keyColour * tint * (D * .25f * k * mx(nl, 0) * sh);
    vec env = seen ? *seen : mirrored(n * (2 * dot(n, v)) - v, m.rough) * ((.35f + .65f * oc) * (1 - .5f * m.rough));
    return c + env * tint * k + m.glow;
}
inline vec lamps(const Surf& m, vec p, vec n, float oc) {
    vec c{};
    for (const Lamp& q : G->lamps) { vec v = q.p - p; float r = len(v); c += m.colour * q.colour * (mx(dot(n, v) / r, 0) / (1 + r * r / (q.reach * q.reach)) * oc); }
    return c;
}
inline float poolOf(vec p) {
    const Light& L = G->light;
    if (L.pool <= 0 && L.windows <= 0) return 1;
    vec v = p - L.poolAt; v = v - L.key * dot(v, L.key);
    if (L.windows > 0) {  // the light on the wall has the shape of the panes, softer than the panes themselves
        vec side = unit(cross(L.key, {0, 1, 0})), up = cross(side, L.key); float w = L.windows, x = std::fabs(repeat(dot(v, side), w)) / w, y = dot(v, up) / w;
        float open = smooth(.30f, .20f, x) * smooth(.95f, .80f, std::fabs(y)), pane = 1 - .45f * smooth(.035f, .012f, x) - .4f * smooth(.03f, .01f, std::fabs(repeat(y, .3f)));
        return .10f + .90f * open * pane;
    }
    return .12f + .88f * smooth(L.pool * 1.35f, L.pool * .45f, len(v) + L.pool * .12f * noise(p * (3 / L.pool)));
}

struct Seen { float d = 1e5f; int id = 0; int obj = -1; vec p; };  // what a pixel met: distance, an edge key, the object, the point
inline vec trace(vec o, vec d, Seen& out, float pxPerM, int depth);

inline float gustAt(float x, float z) {
    vec w = unit({G->wind.x, 0, G->wind.z});
    return smooth(.38f, .68f, fbm2((x * w.x + z * w.z) * .16f - G->t * 1.5f, (-x * w.z + z * w.x) * .07f, 71, 3)) * G->gust;
}
// grass: far away a mottled field, near the camera real blades (18 shells), bent by the gusts
inline vec grassColour(vec o, vec d, float& s, float pxPerM, float& tip) {
    const Mat& a = G->ground; const float gy = G->groundY, H0 = G->grassHeight;
    vec p = o + d * s, lo = rgb(a.c), hi = rgb(a.c2);
    vec c = mix(mix(lo, hi, .35f), hi * .92f, fbm2(p.x * .05f, p.z * .05f, 91, 4)) * (.72f + .30f * noise2(p.x * .9f, p.z * .9f, 92) + .14f * noise2(p.x * 5, p.z * 5, 93));
    float g = gustAt(p.x, p.z), frost = a.wear, near = smooth(60, 26, s);
    c = c * (.86f + .34f * g);
    c = mix(c, rgb(0xbcc0b0), frost * .55f * smooth(.42f, .7f, fbm2(p.x * .22f, p.z * .22f, 94, 3)));
    float far_ = smooth(180, 600, s);
    if (far_ > 0) {  // fields of other crops
        float r = std::floor(p.z / 130 + .3f * std::sin(p.x * .004f)), q = std::floor(p.x / 210 + hash(int(r), 7) * 3);
        c = mix(c, mix(mix(lo, hi, hash(int(q), int(r), 8)), rgb(0x6b533c), .5f * (hash(int(q), int(r), 9) > .6f)), far_ * .8f);
    }
    tip = 0;
    if (near <= 0 || o.y - gy < .03f) return c;
    float s0 = o.y - gy < H0 ? 0 : mx((gy + H0 - o.y) / d.y, 0), step = mn((s - s0) / 18, .35f);
    vec w = unit({G->wind.x, 0, G->wind.z});
    float lean = .05f + .10f * g + .025f * std::sin(G->t * 11 + p.x * 2.1f + p.z * 1.3f) * (.3f + g), k30 = 34 * (.115f / H0), best = 0;
    vec gc = rgb(0x4a4128) * .55f; (void)pxPerM;
    for (int i = 0; i < 18; i++) {
        float si = s0 + step * (i + hash(int(std::floor(p.x * 900)), int(std::floor(p.z * 900)), 1));
        vec q = o + d * si; float k = clamp01((q.y - gy) / H0), x = q.x - w.x * lean * k * k, z = q.z - w.z * lean * k * k;
        float tuft = noise2(x * 2.6f, z * 2.6f, 97), h = noise2(x * k30, z * k30, 95) * .62f + noise2(x * k30 * 2.3f, z * k30 * 2.3f, 96) * .38f;
        h = (h - .22f) * 1.45f * (.55f + .75f * tuft);
        if (h <= k) continue;
        best = k; s = mix(s, si, near);
        gc = mix(lo, hi, clamp01(noise2(x * 24 + 9, z * 24, 98) * 1.1f - .15f + .35f * (tuft - .5f)));
        gc = mix(gc, rgb(0x7f8d54), .35f * noise2(x * 9, z * 9, 99)) * (.26f + 1.05f * k);
        gc = mix(gc, rgb(0xc6cabb), frost * .8f * smooth(.45f, .9f, k) * smooth(.4f, .65f, noise2(q.x * 1.1f, q.z * 1.1f, 94)));
        break;
    }
    tip = near * best;
    return mix(c, gc * (.86f + .34f * g), near);
}
inline vec groundLight(vec o, vec d, float& s, float pxPerM, int depth) {
    const Light& L = G->light;
    vec p = o + d * s, n{0, 1, 0};
    float far_ = s, tip = 0;
    Surf m; vec wet; bool mirror_ = false;
    if (G->ground.kind == GRASS) { m.colour = grassColour(o, d, s, pxPerM, tip); m.rough = 1; p = o + d * s; }
    else { m = surface(G->ground, {p.x, 0, p.z}, n, s * pxPerM); mirror_ = m.mirror > 0; }
    vec q{p.x, mx(p.y, G->groundY + .002f * G->detail), p.z};
    float sh = (depth ? 1 : shadow(q, L.key)) * poolOf(p), oc = 1;
    if (!depth && near_(q, .6f * G->detail * 1.6f)) {
        float o1 = 0, w = 1;
        for (int i = 1; i < 5; i++) { float h = .06f * i * i * G->detail; o1 += w * mx(h - query(q + vec{0, h, 0}, near_(q, h)).d, 0) / h; w *= .62f; }
        oc = clamp01(1 - .5f * o1);
    }
    if (!G->air.room) sh *= mix(1.f, .45f + .55f * smooth(.62f, .40f, fbm2(p.x * .0032f + G->air.cloudTime * .10f, p.z * .0032f, 101, 3)), smooth(15, 50, far_) * clamp01(G->air.clouds * 1.6f));  // shadows of clouds
    vec c;
    if (G->ground.kind == GRASS) {
        c = m.colour * (L.keyColour * (L.key.y * 1.35f * sh) + mix(L.bottom, L.top, .95f) * oc) + lamps(m, p, n, oc);
        c += L.keyColour * (std::pow(clamp01(dot(d, L.key)), 5.f) * .20f * tip * sh);  // light through the blades
    } else {
        if (mirror_ && depth == 0) { vec r = d - n * (2 * dot(d, n)); r.y = std::fabs(r.y); Seen q_; wet = trace(p + n * (.004f * G->detail), r, q_, pxPerM, 1); }
        c = lit(m, n, -d, sh, oc, mirror_ && depth == 0 ? &wet : nullptr) + lamps(m, p, n, oc);
        if (G->air.fade > 0) c = mix(c, skyColour(d), smooth(.9f, 2.7f, far_ / G->air.fade));  // the table melts into the backdrop
    }
    return c;
}
inline vec hitLight(const Hit& h, vec p, vec d, float s, float pxPerM, int depth, Mask mask) {
    const Object& o = G->objects[h.obj];
    vec g = normalAt(p, mx(.0009f * G->detail, .0005f * s), mask, {false, true}), nl = o.f.dirIn(g);
    if (dot(g, d) > 0) g = unit(g - d * (dot(g, d) * 1.02f));
    Surf m = surface(h.m, o.f.in(p), nl, s * pxPerM);
    if (h.m.kind == GLOW) return m.glow * (.80f + .20f * clamp01(-dot(g, d)));  // a little form
    vec n = o.f.dirOut(nl);
    float sh = dot(g, G->light.key) > -.12f ? (depth ? 1 : shadow(p + g * (.010f * G->detail), G->light.key)) * poolOf(p) : 0, oc = depth ? 1 : occlusion(p, g);
    vec r = d - n * (2 * dot(d, n)), mir; bool traced = m.mirror > 0 && depth == 0;
    if (traced) { Seen q; mir = trace(p + g * (.008f * G->detail), r, q, pxPerM, 1); }
    return lit(m, n, -d, sh, oc, traced ? &mir : nullptr) + lamps(m, p, n, oc);
}

// a bare winter tree as a flat picture that always faces the camera: how opaque it is at (x, y) metres from its foot
inline float treeAt(float x, float y, float h, int sd) {
    if (y < 0 || y > h * 1.02f || std::fabs(x) > h * .48f) return 0;
    float trunk = smooth(.030f * h, .020f * h, std::fabs(x + .02f * h * std::sin(y / h * 5 + sd)) + .028f * h * clamp01(y / (h * .6f))) * (y < .6f * h);
    float cx = x / (.42f * h), cy = (y - .60f * h) / (.42f * h), r = std::sqrt(cx * cx + cy * cy) + .22f * (noise2(cx * 3 + sd * 9.f, cy * 3, sd) - .5f);
    if (r > 1) return trunk;
    float dy = y - .16f * h, th = std::atan2(x, dy + .001f), rr = std::sqrt(x * x + dy * dy) / h, wv = .09f * noise2(rr * 9, th * 3, sd + 3);
    float a = std::fabs(noise2(th * 5.f + wv * 4 + sd, rr * 1.6f, sd + 1) - .5f), b = std::fabs(noise2(th * 13 + wv * 7, rr * 5.f, sd + 2) - .5f), c = std::fabs(noise2(th * 37 + wv * 5, rr * 8.f, sd + 4) - .5f);
    float k = mx(smooth(.085f, .03f, a) * (rr < .62f), mx(smooth(.12f, .04f, b), .8f * smooth(.13f, .04f, c) * smooth(.25f, .5f, rr)));
    return mx(trunk, k * smooth(1.f, .72f, r) * .92f);
}

inline vec trace(vec o, vec d, Seen& out, float pxPerM, int depth) {
    out = Seen(); out.p = o + d * 4000.f;
    float dist = 1e5f; int what = 0;  // 0 sky, 1 ground, 2 section wall, 3 object
    if (G->hasGround && d.y < -1e-5f && o.y > G->groundY) {
        float s = (G->groundY - o.y) / d.y;
        if ((o + d * s).z <= G->section) { dist = s; what = 1; }
    }
    if (what == 0 && G->section < 1e8f && d.z < -1e-5f && o.z > G->section) {
        float s = (G->section - o.z) / d.z;
        if ((o + d * s).y < G->groundY) { dist = s; what = 2; }
    }
    float a, b, s = 0; Hit h;
    Mask mask = meets(o, d, a, b);
    vec pane{}; float through = 1;
    if (mask && a < dist && march(o, d, mx(a, .002f * G->detail), mn(b, dist), mask, s, h)) {
        bool hit = true;
        if (h.m.kind == GLASS) {  // look through it once, keep what it mirrors
            vec p = o + d * s, n = normalAt(p, .002f * G->detail, mask);
            float fr = .06f + .94f * std::pow(1 - std::fabs(dot(n, d)), 5.f);
            vec r = d - n * (2 * dot(d, n));
            pane = (G->air.room ? mirrored(r, .1f) : r.y > 0 ? skyColour(r) : G->air.haze * .4f) * fr + G->light.keyColour * (std::pow(clamp01(dot(r, G->light.key)), 260.f) * 2.5f);
            through = mx(.92f - fr * .6f, .3f);
            hit = march(o, d, s, mn(b, dist), mask, s, h, {false, true});
            out.id = 7;
        }
        if (hit) { dist = s; what = 3; }
    }
    out.p = o + d * mn(dist, 4000.f);
    vec c;
    if (what == 3) {
        c = hitLight(h, out.p, d, dist, pxPerM, depth, mask);
        out.obj = h.obj; out.id = 8 + (h.obj + 1) * 4096 + h.m.kind * 128 + (h.m.c % 97) + h.m.part;
    } else if (what == 1) { c = groundLight(o, d, dist, pxPerM, depth); out.id += 1; out.p = o + d * dist; }
    else if (what == 2) {
        vec n{0, 0, 1}, q = out.p; Surf m = surface(G->below, {q.x, q.y - G->groundY, 0}, n, dist * pxPerM);
        float sh = depth ? 1 : shadow(q + vec{0, 0, .004f * G->detail}, G->light.key), oc = occlusion(q, {0, 0, 1});
        c = lit(m, n, -d, sh, oc, nullptr); out.id += 2;
    } else c = skyColour(d);
    if (what && !G->air.room) c = mix(c, G->air.haze, 1 - std::exp(-dist * G->air.fog));
    if (!G->trees.empty()) {  // far ones first
        float T[40], A[40]; int n = 0; float flatLen = std::sqrt(d.x * d.x + d.z * d.z);
        for (size_t i = 0; i < G->trees.size() && n < 40; i++) {
            vec v = G->trees[i].p - o; float D = std::sqrt(v.x * v.x + v.z * v.z), k = (v.x * d.x + v.z * d.z) / D;
            if (k < flatLen * .3f) continue;
            float tt = D / k; if (tt > dist) continue;
            float al = treeAt((v.x * d.z - v.z * d.x) / D * tt, o.y + d.y * tt - G->trees[i].p.y, G->trees[i].h, int(i));
            if (al < .02f) continue;
            int j = n++; while (j > 0 && T[j - 1] < tt) { T[j] = T[j - 1]; A[j] = A[j - 1]; j--; } T[j] = tt; A[j] = al;
        }
        for (int j = 0; j < n; j++) {
            c = mix(c, mix(vec{.085f, .068f, .050f}, G->air.haze, 1 - std::exp(-T[j] * G->air.fog * 1.4f)), A[j]);
            if (A[j] > .5f) { dist = T[j]; out.id = 1; out.obj = -1; out.p = o + d * dist; }
        }
    }
    out.d = dist;
    return c * through + pane;
}

// =====================================================================================================
// 11. Film: rays, anti-aliased edges, lens blur, motion blur, specks, bloom, tone and grain
// =====================================================================================================
struct Eye {  // the camera ready for use
    vec at, fw, rt, up; float fl, raise;
    explicit Eye(const Camera& c) : at(c.eye), raise(c.raise) {
        fw = unit(c.look - c.eye); rt = unit(cross(fw, {0, 1, 0})); up = cross(rt, fw);
        if (c.roll != 0) { float a = std::cos(c.roll), s = std::sin(c.roll); vec r = rt * a + up * s; up = up * a - rt * s; rt = r; }
        fl = 1 / std::tan(c.lens * PI / 360);
    }
    vec ray(float x, float y, int W, int H) const { return unit(rt * ((2 * x - W) / H) + up * (1 - 2 * y / H - raise) + fw * fl); }
    bool project(vec p, int W, int H, float& x, float& y, float& depth) const {
        vec v = p - at; depth = dot(v, fw);
        if (depth < 1e-3f) return false;
        x = (dot(v, rt) / depth * fl * H + W) * .5f; y = (1 - (dot(v, up) / depth * fl + raise)) * .5f * H;
        return true;
    }
};
inline void build(Shot& s, float t) {  // runs the scene and fills in what it left open
    s = Shot(); s.t = t; s.cut = 0;
    hazySun(s);
    ::scene(s, t);
    if (s.objects.size() > 64) { std::fprintf(stderr, "codecinema: %zu objects, only the first 64 are drawn: put more shapes into one add()\n", s.objects.size()); s.objects.resize(64); }
    float far_ = len(s.cam.look - s.cam.eye);
    if (s.detail <= 0) s.detail = clampf(far_ / 6, .02f, 8);
    if (s.cam.focus <= 0) s.cam.focus = far_;
    if (s.air.fade < 0) s.air.fade = far_;
    if (s.cam.shake > 0) {
        float k = s.cam.shake;
        s.cam.eye += vec{wander(t * 2.3f, 1), wander(t * 2.7f, 2), wander(t * 2.5f, 3)} * (k * .4f);
        s.cam.look += vec{wander(t * 3.1f, 4), wander(t * 3.7f, 5), wander(t * 3.3f, 6)} * k;
    }
    s.light.key = unit(s.light.key); s.light.rim = unit(s.light.rim);
}
inline bool finite_(vec c) {  // by the bits: the compiler may assume there are no NaNs
    auto ok = [](float f) { uint32_t u; std::memcpy(&u, &f, 4); return (u & 0x7f800000u) != 0x7f800000u; };
    return ok(c.x) && ok(c.y) && ok(c.z);
}

inline void develop(double t, float fps, int W, int H, int samples, int threads, std::vector<unsigned char>& px) {
    static Shot now, before;
    build(before, mx(float(t) - 1 / 60.f, 0)); build(now, float(t));
    G = &now;
    const Shot& C = now;
    const Eye eye(C.cam), was(before.cam);
    bool moving = C.film.motionBlur > 0 && C.cut == before.cut && len(C.cam.eye - before.cam.eye) < .15f * len(C.cam.look - C.cam.eye);
    const size_t N = size_t(W) * H; const float pxPerM = 2 / (eye.fl * H);
    std::vector<vec> im(N), next(N); std::vector<Seen> g(N);
    std::atomic<int> bad{0};
    auto rows = [&](auto f) {
        std::atomic<int> nx{0}; auto work = [&]() { for (int y; (y = nx++) < H;) f(y); };
        std::vector<std::thread> ts; for (int i = 1; i < threads; i++) ts.emplace_back(work);
        work(); for (auto& q : ts) q.join();
    };
    const float K = H * .5f * eye.fl;  // pixels per metre at one metre
    auto blurOf = [&](float d) { return mn(std::fabs(1 / d - 1 / C.cam.focus) * C.cam.aperture * K * .9f, H * .015f); };  // radius of the lens blur, pixels
    auto squash = [](vec c) { return vec{c.x / (1 + c.x), c.y / (1 + c.y), c.z / (1 + c.z)}; };  // so one bright sample does not own the pixel
    auto shoot = [&](float x, float y, Seen& q) { vec c = trace(C.cam.eye, eye.ray(x, y, W, H), q, pxPerM, 0); if (!finite_(c)) { bad++; c = {}; } return c; };

    rows([&](int y) { for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; im[i] = shoot(x + .5f, y + .5f, g[i]); } });
    // more rays only where neighbours differ: an edge or a jump in brightness
    next = im;
    const int extra = samples >= 9 ? 7 : 3;
    rows([&](int y) {
        static const float O[7][2] = {{.17f, .30f}, {.83f, .38f}, {.45f, .87f}, {.38f, .12f}, {.12f, .70f}, {.88f, .75f}, {.62f, .58f}};
        for (int x = 0; x < W; x++) {
            size_t i = size_t(y) * W + x; bool edge = false; vec a = squash(im[i]);
            const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (auto& d : D) {
                int X = x + d[0], Y = y + d[1]; if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                size_t j = size_t(Y) * W + X; bool loose = g[i].id <= 1 && g[j].id <= 1;
                if (g[i].id != g[j].id && !loose) { edge = true; break; }
                vec b = squash(im[j]) - a;
                if (std::fabs(b.x) + std::fabs(b.y) + std::fabs(b.z) > (loose && C.ground.kind == GRASS ? .55f : .13f)) { edge = true; break; }
            }
            if (!edge || (C.cam.aperture > 0 && blurOf(g[i].d) > H * .003f)) continue;
            vec s = a; Seen q; for (int k = 0; k < extra; k++) s += squash(shoot(x + O[k][0], y + O[k][1], q));
            s = s * (1.f / (extra + 1));
            next[i] = {s.x / mx(1e-3f, 1 - s.x), s.y / mx(1e-3f, 1 - s.y), s.z / mx(1e-3f, 1 - s.z)};
        }
    });
    im = next;
    if (C.cam.aperture > 0) {  // depth of field: gather from a disc; sharp things in front do not smear
        rows([&](int y) { for (int x = 0; x < W; x++) {
            size_t i = size_t(y) * W + x; const float R = H * .015f; vec s = im[i]; float w = 1, c0 = blurOf(g[i].d);
            for (int k = 0; k < 34; k++) {
                float r = R * std::sqrt((k + .5f) / 34), a = k * 2.39996f + 6.28f * hash(x, y, 5);
                int X = x + int(std::lround(r * std::cos(a))), Y = y + int(std::lround(r * std::sin(a))); if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                size_t j = size_t(Y) * W + X; float c = blurOf(g[j].d); if (g[j].d > g[i].d) c = mn(c, c0 * 1.2f);
                float q = clamp01(c - r + 1); if (q <= 0) continue; s += im[j] * q; w += q;
            }
            next[i] = s * (1 / w); } });
        im = next;
    }
    if (moving) {  // where was this point 1/60 s ago? smear along the way it came
        rows([&](int y) { for (int x = 0; x < W; x++) {
            size_t i = size_t(y) * W + x; vec p = g[i].p; int ob = g[i].obj;
            if (ob >= 0 && ob < int(before.objects.size())) p = before.objects[ob].f.out(C.objects[ob].f.in(p));
            if (g[i].id == 0) p = p - C.cam.eye + before.cam.eye;
            float X, Y, dz; next[i] = im[i]; if (!was.project(p, W, H, X, Y, dz)) continue;
            float vx = (x + .5f - X) * C.film.motionBlur, vy = (y + .5f - Y) * C.film.motionBlur, l = std::hypot(vx, vy), M = H * .055f; if (l < .8f) continue;
            if (l > M) { vx *= M / l; vy *= M / l; }
            vec s = im[i]; float w = 1, j0_ = hash(x, y, 8) - .5f;
            for (int q = 0; q < 13; q++) {
                float u = (q + .5f + j0_) / 13 - .5f; int xx = int(x + vx * u + .5f), yy = int(y + vy * u + .5f); if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
                size_t j = size_t(yy) * W + xx; if (g[j].obj != ob && g[j].obj >= 0) continue; s += im[j]; w += 1;
            }
            next[i] = s * (1 / w); } });
        im = next;
    }
    for (const Dot& p : C.dots) {  // dust, spray, sparks: soft round specks with their own lens blur
        float X, Y, d; if (!eye.project(p.p, W, H, X, Y, d) || d < .02f * C.detail) continue;
        float cc = blurOf(d) * .8f, r0 = p.r / d * K, r = std::sqrt(r0 * r0 + cc * cc + .25f), al = p.alpha * mn(1, (r0 * r0 + .25f) / (r * r)); if (r > H * .3f) continue;
        int R = int(r * 2.2f) + 1; float far_ = len(p.p - C.cam.eye);
        for (int y = int(mx(0, Y - R)); y <= mn(H - 1, Y + R); y++) for (int x = int(mx(0, X - R)); x <= mn(W - 1, X + R); x++) {
            size_t i = size_t(y) * W + x; if (g[i].d < far_ - p.r * .4f) continue;
            float dx = x + .5f - X, dy = y + .5f - Y, q = std::exp(-(dx * dx + dy * dy) / (r * r)) * al; if (q < .003f) continue;
            if (p.light) im[i] += p.colour * q; else im[i] = mix(im[i], p.colour, mn(1, q));
        }
    }
    // bloom: what is brighter than white, at a quarter of the size, blurred
    int bw = (W + 3) / 4, bh = (H + 3) / 4; std::vector<vec> b(size_t(bw) * bh), b2(b.size());
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        vec s{}; int n = 0;
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { int X = x * 4 + i, Y = y * 4 + j; if (X < W && Y < H) { vec c = im[size_t(Y) * W + X]; c = {mn(c.x, 8), mn(c.y, 8), mn(c.z, 8)}; float l = mx(c.x, mx(c.y, c.z)); s += c * (mx(0, l - 1.1f) / mx(l, .01f)); n++; } }
        b[size_t(y) * bw + x] = s * (1.f / n);
    }
    int br = std::max(2, bh / 34); float sg = br * .5f;
    auto blur = [&](std::vector<vec>& s, std::vector<vec>& d, int dx, int dy) { for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) { vec a{}; float w = 0; for (int k = -br; k <= br; k++) { int X = std::clamp(x + dx * k, 0, bw - 1), Y = std::clamp(y + dy * k, 0, bh - 1); float q = std::exp(-k * k / (2 * sg * sg)); a += s[size_t(Y) * bw + X] * q; w += q; } d[size_t(y) * bw + x] = a * (1 / w); } };
    blur(b, b2, 1, 0); blur(b2, b, 0, 1);
    px.assign(N * 3, 0); const int frame = int(std::lround(t * fps));
    rows([&](int y) { for (int x = 0; x < W; x++) {
        size_t i = size_t(y) * W + x; float u = (x + .5f) / 4 - .5f, v = (y + .5f) / 4 - .5f;
        int X = std::clamp(int(std::floor(u)), 0, std::max(0, bw - 2)), Y = std::clamp(int(std::floor(v)), 0, std::max(0, bh - 2)), X1 = std::min(X + 1, bw - 1), Y1 = std::min(Y + 1, bh - 1);
        float a = clamp01(u - X), c = clamp01(v - Y); vec bl = mix(mix(b[size_t(Y) * bw + X], b[size_t(Y) * bw + X1], a), mix(b[size_t(Y1) * bw + X], b[size_t(Y1) * bw + X1], a), c);
        vec q = im[i] + bl * C.film.bloom; float vx = (x + .5f) / W - .5f, vy = (y + .5f) / H - .45f;
        q = q * (1 - C.film.vignette * clamp01(vx * vx * 1.1f + vy * vy * 1.2f)) * C.film.exposure;
        auto tone = [](float e, float lift) { e = mx(e, 0) + lift; e = (e * (2.51f * e + .03f)) / (e * (2.43f * e + .59f) + .14f); return std::pow(clamp01(e), 1 / 2.2f); };
        float lift = C.air.room ? .003f : 0, gr = (hash(x, y, frame) - .5f) * C.film.grain;
        vec e{tone(q.x * 1.02f, .001f + lift) + gr, tone(q.y, .0015f + lift) + gr, tone(q.z * .98f, .003f + lift) + gr};
        float lu = .3f * e.x + .55f * e.y + .15f * e.z; e = mix(vec{lu * .985f, lu, lu * 1.02f}, e, C.film.saturation);
        px[i * 3] = (unsigned char)(clamp01(e.x) * 255 + .5f); px[i * 3 + 1] = (unsigned char)(clamp01(e.y) * 255 + .5f); px[i * 3 + 2] = (unsigned char)(clamp01(e.z) * 255 + .5f);
    } });
    if (bad) std::fprintf(stderr, "codecinema: %d rays were not finite at t=%.3f\n", int(bad), t);
}

// The program: scene FROM TO WIDTH HEIGHT FPS OUTDIR [SAMPLES]. SAMPLES >= 9 takes 8 rays on edges instead of 4.
// a request for 540x960 is drawn at 720x1280 (sharper after scaling up).
// CODECINEMA_EXACT_SIZE=1 keeps the size asked for. TIME, in seconds, for a still: from = to = seconds * fps.
inline int run(int argc, char** argv) {
    if (argc < 7) { std::fprintf(stderr, "usage: %s FROM TO WIDTH HEIGHT FPS OUTDIR [SAMPLES]\n", argv[0]); return 2; }
    int from = std::atoi(argv[1]), to = std::atoi(argv[2]), W = std::atoi(argv[3]), H = std::atoi(argv[4]), samples = argc > 7 ? std::atoi(argv[7]) : 4, threads = 1;
    double fps = std::atof(argv[5]); std::string out = argv[6];
    if (W == 540 && H == 960 && !std::getenv("CODECINEMA_EXACT_SIZE")) { W = 720; H = 1280; }
    if (const char* j = std::getenv("CODECINEMA_THREADS")) threads = std::max(1, std::atoi(j));
    std::vector<unsigned char> px;
    for (int f = from; f <= to; f++) {
        develop(f / fps, float(fps), W, H, samples, threads, px);
        char name[64]; std::snprintf(name, sizeof name, "/f%05d.ppm", f);
        std::string path = out + name, tmp = path + ".tmp";
        FILE* fh = std::fopen(tmp.c_str(), "wb"); if (!fh) { std::perror(tmp.c_str()); return 1; }
        std::fprintf(fh, "P6\n%d %d\n255\n", W, H); std::fwrite(px.data(), 1, px.size(), fh); std::fclose(fh);
        std::rename(tmp.c_str(), path.c_str());
    }
    return 0;
}

// =====================================================================================================
// 12. Specks in the air
// =====================================================================================================
inline void dust(Shot& s, int n, vec centre, vec half, float r = .004f, float alpha = .25f, vec colour = {1, .85f, .55f}) {  // motes in a sunbeam
    for (int i = 0; i < n; i++) {
        vec p{(rnd(i, 1) * 2 - 1) * half.x, (rnd(i, 2) * 2 - 1) * half.y, (rnd(i, 3) * 2 - 1) * half.z}, w{std::sin(s.t * .5f + i), std::sin(s.t * .37f + i * 2.f), std::sin(s.t * .43f + i * 3.f)};
        s.dot(centre + p + w * (.05f * mx(half.x, half.y)), r * (.6f + .8f * rnd(i, 4)), colour, alpha * (.4f + .6f * rnd(i, 5)), true);
    }
}
inline void windBits(Shot& s, int n, vec centre, vec half, float speed = 7, vec colour = {.30f, .26f, .12f}, float r = .008f, float alpha = .8f) {  // chaff and leaves blown through a box
    vec w = unit(s.wind);
    for (int i = 0; i < n; i++) {
        float L = 2 * half.x, q = rnd(i, 61) * L + s.t * speed * (.7f + .6f * rnd(i, 62)); q -= std::floor(q / L) * L;
        vec side = unit(cross(w, {0, 1, 0})), p = centre + w * (q - half.x) + side * ((rnd(i, 64) * 2 - 1) * half.z + .15f * std::sin(s.t * 4.3f + i * 2)) + vec{0, (rnd(i, 63) * 2 - 1) * half.y + .10f * std::sin(s.t * 6 + i), 0};
        for (int k = 0; k < 3; k++) s.dot(p + w * (-1.1f * k * r), r * (.6f + .8f * rnd(i, 65)), colour, alpha);
    }
}
inline void windLines(Shot& s, int n, vec centre, vec half, float speed = 12, float alpha = .35f, float length = 1.4f) {  // pale streaks that show the wind; half.x along it
    vec w = unit(s.wind), side = unit(cross(w, {0, 1, 0}));
    for (int i = 0; i < n; i++) {
        float L = 2 * half.x, q = rnd(i, 81) * L + s.t * speed * (.8f + .4f * rnd(i, 82)); q -= std::floor(q / L) * L;
        vec p = centre + w * (q - half.x) + side * ((rnd(i, 84) * 2 - 1) * half.z) + vec{0, (rnd(i, 83) * 2 - 1) * half.y, 0};
        float r = length * .010f, fade = bump01(q / L);
        for (int k = 0; k < 40; k++) s.dot(p + w * (length * k / 40) + vec{0, length * .03f * std::sin(k * .12f + i), 0}, r, {.9f, .95f, 1.f}, alpha * fade * std::sin((k + .5f) / 40 * PI), true);
    }
}
inline void spray(Shot& s, vec from, vec velocity, int n, float spread = 1, vec colour = {.55f, .58f, .58f}, float alpha = .3f) {  // water or dust thrown up
    for (int i = 0; i < n; i++) {
        float life = std::fmod(s.t * 1.9f + rnd(i, 71), 1.f), T = life * .7f;
        vec v = velocity * (.4f + .7f * rnd(i, 72)) + vec{rnd(i, 73) - .5f, .6f * rnd(i, 75), rnd(i, 74) - .5f} * (2 * spread), p = from + v * T + vec{0, -4.9f * T * T, 0};
        if (s.hasGround && p.y < s.groundY) continue;
        bool fine = i % 3; s.dot(p, spread * (fine ? .05f + .16f * life : .014f), colour, alpha * (1 - life) * (fine ? .4f : 2.5f));
    }
}
// sparks from a grinder or a torch; size: how big the thing is (1 = a man's reach)
inline void sparks(Shot& s, vec from, vec velocity, int n, float size = 1) {
    for (int i = 0; i < n; i++) {
        float rate = 1.6f + 1.4f * rnd(i, 91), life = std::fmod(s.t * rate + rnd(i, 92), 1.f), T = life / rate;
        vec v = velocity * (.45f + .8f * rnd(i, 93)) + vec{rnd(i, 94) - .5f, rnd(i, 95) - .35f, rnd(i, 96) - .5f} * (len(velocity) * .55f);
        for (int k = 0; k < 6; k++) {
            float q = T - k * .007f; if (q < 0) break;
            vec p = from + v * q + vec{0, -4.9f * q * q * size, 0}; if (s.hasGround && p.y < s.groundY) continue;
            s.dot(p, .0035f * size * (1 - .1f * k), mix(vec{6, 3.6f, 1.4f}, vec{3.2f, .8f, .12f}, life), (1 - life) * (1 - .15f * k), true);
        }
    }
    s.dot(from, .05f * size, {5, 3.2f, 1.5f}, .55f + .25f * wander(s.t * 23, 9), true);
}

// =====================================================================================================
// 13. Structures: members, joints, loads. Distances take local points; y up, metres
// =====================================================================================================
// a rolled I section along local y (see `along`): depth over the flanges, width of a flange
inline float iBeam(vec q, float half, float depth, float width, float flange = .02f, float web = .013f) {
    vec p{q.x, q.y, std::fabs(q.z)};
    float f = box(p - vec{0, 0, depth * .5f - flange * .5f}, {width * .5f, half, flange * .5f}), w = box(p, {web * .5f, half, depth * .5f - flange});
    return smin(f, w, .02f);
}
inline float iBeam(vec p, vec a, vec b, float depth, float width, vec face = {0, 0, 1}) { Member m = along(p, a, b, face); return iBeam(m.q, m.half, depth, width, depth * .07f, depth * .045f); }
inline float rect(vec p, vec a, vec b, float w, float d, vec face = {0, 0, 1}) { Member m = along(p, a, b, face); return box(m.q, {w * .5f, m.half, d * .5f}); }  // concrete beam, timber
inline float tube(vec p, vec a, vec b, float r, float wall = .01f) { Member m = along(p, a, b); float q = std::hypot(m.q.x, m.q.z); return mx(std::fabs(q - r + wall * .5f) - wall * .5f, std::fabs(m.q.y) - m.half); }
// a flat truss in the x-y plane from x = -L/2 to L/2, chords h apart, n bays, diagonals turned about at mid-span
inline float truss(vec p, float L, float h, int n, float r) {
    float bay = L / n, d = mn(bar(p, {-L / 2, h / 2, 0}, {L / 2, h / 2, 0}, r * 1.25f), bar(p, {-L / 2, -h / 2, 0}, {L / 2, -h / 2, 0}, r * 1.25f));
    float i = clampf(std::floor((p.x + L / 2) / bay), 0, n - 1);
    for (float k = mx(0, i - 1); k <= mn(n - 1.f, i + 1); k++) {
        float a = -L / 2 + k * bay, b = a + bay; bool left = k < n * .5f;
        d = mn(d, bar(p, {a, left ? h / 2 : -h / 2, 0}, {b, left ? -h / 2 : h / 2, 0}, r * .8f));
        d = mn(d, bar(p, {a, -h / 2, 0}, {a, h / 2, 0}, r * .8f));
        if (k == n - 1) d = mn(d, bar(p, {b, -h / 2, 0}, {b, h / 2, 0}, r * .8f));
    }
    return d;
}
inline float cable(vec p, vec a, vec b, float sag, float r, int n = 12) {  // hangs by `sag` at mid-span
    float d = 1e9f; vec was = a;
    for (int i = 1; i <= n; i++) { float t = float(i) / n; vec q = mix(a, b, t); q.y -= sag * 4 * t * (1 - t); d = mn(d, bar(p, was, q, r)); was = q; }
    return d;
}
// a grid of hexagonal bolt heads on a plate that faces +z: nx by ny, `pitch` apart, heads of radius r
inline float bolts(vec p, int nx, int ny, float pitch, float r) {
    float ox = (nx & 1) ? 0 : pitch * .5f, oy = (ny & 1) ? 0 : pitch * .5f;
    float x = p.x - ox - pitch * clampf(std::round((p.x - ox) / pitch), -float(nx / 2), float((nx - 1) / 2)), y = p.y - oy - pitch * clampf(std::round((p.y - oy) / pitch), -float(ny / 2), float((ny - 1) / 2));
    float ax = std::fabs(x), ay = std::fabs(y), hex = mx(ax * .866f + ay * .5f, ay) - r;
    return mn(mx(hex, std::fabs(p.z) - r * .7f), mx(std::hypot(x, y) - r * .5f, std::fabs(p.z) - r * 1.25f));
}
// the bars inside a column of half-size hx, hz and half-height hy: n bars a side, ties every `tie` metres
inline float rebarCage(vec p, float hx, float hy, float hz, int n, float r, float tie = .15f) {
    float gx = 2 * hx / (n - 1), gz = 2 * hz / (n - 1), kx = -hx + gx * clampf(std::round((p.x + hx) / gx), 0, n - 1), kz = -hz + gz * clampf(std::round((p.z + hz) / gz), 0, n - 1);
    float dx = std::hypot(p.x - kx, std::fabs(p.z) - hz), dz = std::hypot(std::fabs(p.x) - hx, p.z - kz);
    float rib = .06f * r * std::sin(p.y * 400), d = mx(mn(dx, dz) - r - rib, std::fabs(p.y) - hy);
    float y = p.y - tie * clampf(std::round(p.y / tie), -std::floor(hy / tie), std::floor(hy / tie));
    float bx = std::fabs(p.x) - hx, bz = std::fabs(p.z) - hz, ring = mx(bx, bz) > 0 ? std::hypot(mx(bx, 0), mx(bz, 0)) : -mx(bx, bz);
    return mn(d, std::hypot(ring, y) - r * .55f) * .9f;
}
// an arrow from a to b, the head at b: use with glowing()
inline float arrow(vec p, vec a, vec b, float r) {
    vec d = unit(b - a), neck = b - d * mn(r * 5, len(b - a) * .5f);
    float al = dot(p - neck, d), L = len(b - neck), rad = len(p - neck - d * al), cone_ = mx((rad - r * 2.6f * (1 - al / L)) * .85f, mx(-al, al - L));
    return mn(bar(p, a, neck, r), cone_);
}
// beads that run along a line of points, towards the last one: the way a load travels. phase = t * speed
inline float loadPath(vec p, const vec* pt, int n, float r, float phase, float gap) {
    float d = 1e9f, run = 0;
    for (int i = 0; i + 1 < n; i++) {
        vec ax = pt[i + 1] - pt[i]; float L = len(ax); ax = ax / L; float al = dot(p - pt[i], ax);
        float k = clampf(std::round((al + run - phase) / gap) * gap + phase - run, 0, L);
        d = mn(d, mn(bar(p, pt[i], pt[i + 1], r * .28f), len(p - pt[i] - ax * k) - r)); run += L;
    }
    return d;
}
// A facade as a Paint: glass between floors and mullions. Use it as window().with(facade<40, 15>): floors 4.0 m, panes 1.5 m
template <int FLOOR_DM, int PANE_DM> inline void facade(Surf& s, vec p, vec n, float px) {
    float F = FLOOR_DM * .1f, P = PANE_DM * .1f, u, v; flat(p, n, u, v);
    if (std::fabs(n.y) > .7f) { s.colour = rgb(0x6f6c66) * (.7f + .5f * fbm(p * .3f)); s.mirror = 0; s.rough = .9f; s.shine = .03f; return; }  // the roof
    float k = smooth(P * .8f, P * .25f, px), slab = smooth(F * .14f + px * .5f, F * .14f - px * .5f, std::fabs(repeat(v, F))), bar_ = smooth(P * .07f + px * .5f, P * .07f - px * .5f, std::fabs(repeat(u, P))) * k;
    float solid = mx(slab, bar_), room = hash(int(std::floor(u / P)), int(std::floor(v / F)), 17);
    s.colour = mix(s.colour * (.5f + 1.1f * room * k), rgb(0xa8a49a), solid); if (room > .93f && solid < .5f) s.glow = vec{.8f, .55f, .28f} * (.5f * k);
    s.mirror = solid > .6f ? 0 : 1; s.rough = mix(s.rough, .7f, solid); s.shine = mix(.10f, .035f, solid);
}
// a town of box buildings in cells `pitch` metres wide, up to `high`; keep a clear square of half-size `clear` round the origin
inline float town(vec p, float pitch, float high, float clear) {
    int i = int(std::floor(p.x / pitch)), k = int(std::floor(p.z / pitch)); float cx = (i + .5f) * pitch, cz = (k + .5f) * pitch, border = mn(pitch * .5f - std::fabs(p.x - cx), pitch * .5f - std::fabs(p.z - cz)) + pitch * .13f;
    if (std::fabs(cx) < clear && std::fabs(cz) < clear) return mx(border, .1f);
    float h = high * (.18f + .82f * std::pow(hash(i, k, 61), 2.4f)), w = pitch * (.26f + .08f * hash(i, k, 62)), d = pitch * (.26f + .08f * hash(i, k, 63));
    float b = box(p - vec{cx, h * .5f, cz}, {w, h * .5f, d}); if (hash(i, k, 64) > .5f) b = mn(b, box(p - vec{cx, h * .5f + 3, cz}, {w * .5f, h * .5f, d * .5f}));
    return mn(b, border);
}
// Sway: where a point of height y stands when the top (at height H) has moved by `top` metres. Use it on p before
// the shapes: p.x -= sway(p.y, H, top). A cantilever: little at the foot, most of the turn near the top.
inline float sway(float y, float H, float top) { float k = clamp01(y / H); return top * k * k * (3 - k) * .5f; }
inline float swing(float t, float period, float amp, float damp = 0) { return amp * std::exp(-damp * t) * std::sin(2 * PI * t / period); }  // a free swing that dies out
// Collapse: how far a floor has fallen t seconds after it lost its support (free fall that lands after `drop` metres)
inline float fallen(float t, float drop) { return t <= 0 ? 0 : mn(4.905f * t * t, drop); }
// a storey that folds: 0 upright .. 1 flat; use it as the angle of the columns (acos of what is left of the height)
inline float buckled(float y, float half, float amp) { return amp * std::cos(clampf(y / half, -1, 1) * PI * .5f); }  // sideways bow of a column at height y from its middle

}  // namespace codecinema
