// A visitor in a gown before a long table with a white cloth, in an old painted room.
// STILL 60
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

void hall(Surf& s, vec p, vec, float) {  // what the old picture shows: a dark hall, its floor, three windows on a landscape
    if (s.rough > .8f) return;           // the paint has fallen off here
    vec c = mix(rgb(0x3a3026), rgb(0x54483a), noise(p * 2.2f)); float ax = std::fabs(p.x), dy = p.y - 3.6f;
    if (dy < -.55f) c = mix(rgb(0x5a3f28), rgb(0x3a2818), smooth(.03f, .01f, std::fabs(repeat(p.x / -dy, .55f)) * .5f));
    if (dy > .62f * ax - .4f && ax > 1.15f) c = c * (.6f + .5f * (std::fabs(repeat(ax, .42f)) < .13f));
    float x = std::fabs(ax < .5f ? ax : ax - .92f), w = ax < .5f ? .40f : .20f, h = ax < .5f ? .95f : .72f, in = mx(x - w, std::fabs(dy - .12f - h * .35f) - h * .5f);
    if (in < .05f) c = rgb(0xa08a5c) * .8f;
    if (in < 0) { float hill = .10f + .22f * fbm({p.x * 2.4f, 0, 5}); c = dy < hill - .12f ? mix(rgb(0x2f4a35), rgb(0x54708a), clamp01(dy * 3 + .8f)) : mix(rgb(0xcfdce0), rgb(0x5a86b8), clamp01(dy * 1.3f)); }
    s.colour = c * (.75f + .4f * fbm(p * 5));
}
const Mat WALL = plaster(0x8f7a5c, .30f), LINEN = cloth(0xd6cfbf), FRESCO = flakingPaint(0x6d3f2c, 0xb9a988, .5f).with(hall);

void scene(Shot& s, float t) {
    float u = prog(t, 0, 5), up = ease(prog(t, 1.4f, 2.6f));
    oldRoom(s);
    s.ground = tiles();
    s.cam = move(look({-.34f, 1.96f, 8.0f}, {-.06f, 2.60f, .6f}, 42, .014f), look({.14f, 2.14f, 6.9f}, {-.02f, 2.68f, .6f}, 42, .014f), u);
    s.cam.focus = len(s.cam.eye - vec{-.62f, 1.4f, 2.05f}) + .5f;
    s.lamp({.4f, 4.7f, 3.4f}, {1.5f, 1.3f, 1.0f}, 3.2f);
    s.light.poolAt = {.9f, .9f, 0};

    s.add(at({0, 0, 0}), block({0, 3.5f, -.1f}, {6, 3.6f, .35f}), [=](Map& m, vec p) {  // the wall: a dado, a moulding, a painted field
        m.add(p.z, p.y > 2.05f && p.y < 4.9f && std::fabs(p.x) < 3.4f ? FRESCO : WALL);
        float rim = mn(std::fabs(p.y - 2.05f), std::fabs(p.y - 4.9f));
        if (std::fabs(p.x) > 3.4f) rim = 9;
        m.add(smin(p.z, std::hypot(rim, p.z) - .05f, .03f), rim < .1f ? stone(0xb8a684) : WALL);
    });
    s.add(at({0, 0, 1.05f}), block({0, .55f, 0}, {2.9f, .60f, .54f}), [=](Map& m, vec p) {  // the table, its cloth, the bread
        m.add(box(p - vec{0, .84f, 0}, {2.7f, .02f, .36f}), wood());
        for (float x : {-2.2f, 0.f, 2.2f}) m.add(box(p - vec{x, .42f, 0}, {.05f, .42f, .30f}), wood());
        float top = roundBox(p - vec{0, .87f, 0}, {2.76f, .014f, .40f}, .012f);
        m.add(smin(top, hangingCloth(p - vec{0, .875f, .405f}, 5.5f, .52f, .032f, t, .01f), .02f), LINEN);
        float x = repeat(p.x - .2f, .62f, 3); int i = int(std::round((p.x - .2f) / .62f));
        m.add(ellipsoid(vec{x - .1f * rnd(i, 1), p.y - .915f, p.z - .12f * rnd(i, 2)}, {.095f, .048f, .075f}), i % 3 ? plain(0xb8763a, .7f) : clay());
    });
    // the visitor: back to us, one hand rises towards the painting (the person's own frame: z is where he looks)
    Pose j = standing(-.05f);
    lookAt(j, {.2f, 1.62f + .35f * up, 1});
    reach(j, 1, mix(vec{-.20f, .90f, .14f}, vec{-.42f, 1.50f, .44f}, up), {0, -.3f, 1}, {0, 1, .3f}, OPEN);
    reach(j, 0, {.12f, 1.05f, .22f}, {-1, 0, 0}, {-.6f, .1f, .5f});
    Clothes w; w.robe = true; w.top = w.legs = cloth(0x8a2420); w.head = BERET; w.hat = cloth(0x1c1a1e); w.hair.c = 0x4a3524;
    addPerson(s, {-.62f, 0, 2.25f}, PI - .22f, j, w, 1.1f);
    dust(s, 60, {0, 2.6f, 3}, {2, 1.6f, 1.6f}, .005f, .18f);
}
int main(int c, char** v) { return run(c, v); }
