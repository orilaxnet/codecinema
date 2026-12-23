// A gloved hand rolls an egg in wet paste over a wooden table.
// STILL 48
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

const Mat PASTE = mud(0x7d715e, .8f), SHELL = plain(0xe4eae2, .35f);
void smeared(Surf& s, vec p, vec, float) {  // paste on the finger tips; p in the hand's frame, tips far from the wrist
    float k = smooth(.138f, .158f, len(p) + .022f * (fbm(p * 150) - .5f));
    s.colour = mix(s.colour, rgb(0x6a6152) * (.7f + .5f * fbm(p * 300)), .85f * k); s.rough = mix(s.rough, .55f, k);
}
const Mat DIRTY = rubber(0x1f648c).with(smeared);

float egg(vec p) {  // 63 x 47 mm, blunt end at -y
    float k = 1 / (.0235f * (1 - 3.5f * p.y)); vec q{p.x * k, p.y / .0315f, p.z * k};
    vec g{q.x * k, q.y / .0315f, q.z * k}; float a = len(q);
    return a * (a - 1) / (len(g) + 1e-5f);
}
float coat(vec q) { return .0024f + .0016f * noise(q * 140) + .0009f * fbm(q * 420); }  // how thick the paste lies

void scene(Shot& s, float t) {
    float u = prog(t, 0, 3), st = std::sin(u * 6.2832f * 2.1f + .6f), done = mix(.015f, -.039f, ease(u));
    warmStudio(s);
    s.ground = wood(); s.groundY = -.085f;
    s.cam = move(look({-.030f, .105f, .31f}, {.001f, .013f, 0}, 33, .009f), look({.025f, .080f, .27f}, {.001f, .013f, 0}, 33, .009f), u);

    // the egg lies along x and rocks under the finger; the paste creeps from left to right
    Frame lie = aim({0, .0015f, 0}, {1, .10f, .05f}, rotX({0, 0, 1}, .5f * std::sin(t * 1.4f)));
    s.add(lie, ball({0, 0, 0}, .038f), [=](Map& m, vec p) {
        float d = egg(p), in = p.y + .009f * (fbm(p * 120) - .5f) - done;  // > 0: under paste
        m.add(d, SHELL);
        m.add((d - coat(p) * smooth(-.001f, .005f, in) + .0006f * (in < 0)) * .75f, PASTE);
    });
    // the left hand is the bowl, the right hand's two fingers rub
    addHand(s, handAt({-.093f, -.0435f, .007f}, {1, .02f, -.05f}, {0, 1, .12f}, CUP, false), DIRTY);
    Fingers rub = PRESS; rub.curl[0] += .04f * st;
    float x = done * .62f + .0035f + .0125f * st, y = .0235f * std::sqrt(mx(.05f, 1 - (x / .035f) * (x / .035f))) + .0095f;
    addHand(s, handTouching({x, y, .0055f}, {-.80f, -.42f, .10f}, {-.42f, -.9f, 0}, rub, true), DIRTY);
    dust(s, 24, {0, .06f, 0}, {.12f, .08f, .08f}, .0004f, .15f);
}
int main(int c, char** v) { return run(c, v); }
