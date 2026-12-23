// A ground-crew woman leans into the wind on an airfield.
// STILL 45
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

void scene(Shot& s, float t) {
    float u = prog(t, 0, 3), X = .66f * (t - 1.4f);
    hazySun(s);
    s.wind = {-1, 0, .22f}; s.gust = 1.4f;
    s.cam = move(look({X + 1.6f, .42f, 4.75f}, {X + .55f, 1.10f, -.85f}, 47, .03f), look({X + .4f, .85f, 4.25f}, {X + .42f, 1.10f, -.85f}, 47, .03f), u);
    s.cam.focus = 4.8f; s.cam.shake = .02f;
    s.light.key = unit({.38f, .40f, .60f});

    Pose j = walking((t + .1f) * 6.3f, .30f);          // one arm holds the scarf, the wind takes its ends
    reach(j, 0, j.head + vec{.135f, .045f, .075f}, {-1, 0, -.2f}, {-.3f, .75f, -.35f});
    j.elbow[0] = {.5f, -.4f, .5f};
    Clothes w; w.head = HEADSCARF;
    addPerson(s, {X, 0, 0}, PI / 2 - .05f, j, w);
    s.add(at(vec{X, 0, 0} + rotY(j.head, PI / 2)), ball({-.2f, 0, 0}, .30f), [=](Map& m, vec p) {
        vec q[4] = {{-.085f, .0f, 0}}; for (int k = 1; k < 4; k++) q[k] = q[k - 1] + vec{-.095f, -.012f + .016f * k * std::sin(t * 23 - k * 1.3f), .02f * k * std::sin(t * 19 - k * 1.7f)};
        m.add(ribbon(p, q, 4, .022f), w.hat);
    });
    // far behind: a camouflaged blister hangar and a tank lorry in the haze
    s.add(at({16, 0, -60}, 0, .1f), block({0, 4, 0}, {15, 5, 23}), [=](Map& m, vec p) {
        float r = std::hypot(p.x, p.y + 5) - 14; m.add(mx(r, std::fabs(p.z) - 22), plaster(0x5c6350, 0)); });
    s.add(at({-13, 0, -22}, 0, .55f), block({0, 1.4f, 0}, {4.4f, 1.9f, 1.6f}), [=](Map& m, vec p) {
        m.add(roundBox(p - vec{2.6f, 1.35f, 0}, {.85f, .9f, 1.0f}, .12f), paintedSteel(0x566070, .2f));
        m.add(bar(p, {-3.2f, 1.75f, 0}, {1.1f, 1.75f, 0}, .85f), paintedSteel(0x5c6350, .3f));
        m.add(box(p - vec{-.3f, .75f, 0}, {3.6f, .12f, .8f}), iron());
        for (float x : {-2.4f, -1.2f, 2.5f}) m.add(cylY(rotX(p - vec{x, .48f, 0}, PI / 2), .48f, 1.05f), leather(0x1c1c1c)); });
    for (int i = 0; i < 20; i++) s.trees.push_back({{-90 + 180 * rnd(i, 150), 0, -95 - 25 * rnd(i, 151)}, 9 + 8 * rnd(i, 152)});
    windBits(s, 80, {X, .7f, 1}, {6, .8f, 2.2f}, 10);
}
int main(int c, char** v) { return run(c, v); }
