// The middle column of a building is cut; its load finds the way over the beam to the neighbours.
// STILL 66
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

void scene(Shot& s, float t) {
    float cut = ease(prog(t, .6f, 3.0f)), gap = .24f * cut, share = ease(prog(t, 1.2f, 3.2f));
    clearSky(s);
    s.air.skyline = .8f; s.air.treeLine = .5f;
    s.light.key = unit({-.55f, .60f, .62f});
    s.ground = asphalt(); s.section = .35f;                       // the ground is opened at the building's front
    s.cam = move(look({5.0f, 4.0f, 24.0f}, {.1f, 6.0f, -1}, 42), look({2.4f, 2.8f, 20.5f}, {0, 5.2f, -1}, 42), prog(t, 0, 5));
    s.detail = 1.6f;

    const float B = 4.2f;                                         // metres from column to column
    s.add(at({0, 0, 0}), block({0, 8.0f, -3.2f}, {4.8f, 8.1f, 3.6f}), [=](Map& m, vec p) {  // the frame, cut open in front
        const float floors = 3.2f; vec q = p; q.x = repeat(p.x, B, 1);
        float y = p.y < 4.2f ? p.y - 4.0f : repeat(p.y - 4.0f, floors), slab = box({p.x, y, p.z + 3.2f}, {B + .4f, .13f, 3.2f});
        float beam = box({p.x, y + .30f, p.z + .25f}, {B + .4f, .22f, .22f}), col = box(q - vec{0, 8, -.25f}, {.26f, 8, .26f}), back = box(q - vec{0, 8, -5.8f}, {.26f, 8, .26f});
        float hole = std::fabs(p.x) < 3 ? box(p - vec{0, 1.55f, -.25f}, {.5f, gap, .5f}) : 9.f;
        m.add(mx(mn(col, back), -hole), concrete(0xb0aa9d));
        m.add(mn(slab, beam), p.z > -.035f ? hatch().sized(2.2f) : concrete(0xa9a498));
        if (gap > .002f) m.add(rebarCage(p - vec{0, 1.55f, -.25f}, .20f, .25f, .20f, 4, .014f, .12f), steel(0x8a5a3a, .6f).worn(.8f));
        if (p.y > 4) {  // back wall with windows, partitions
            float wx = repeat(p.x + B * .5f, B, 1), wall = box(p - vec{0, 10, -6.1f}, {B + .4f, 6.1f, .1f}), win = box({wx, y - 1.75f, p.z + 6.1f}, {.95f, .75f, .3f});
            m.add(mx(wall, -win), plaster(0xd8cfbc, .1f)); m.add(box({wx, y - 1.75f, p.z + 6.12f}, {.95f, .75f, .02f}), window(0x9fb4c0));
            m.add(box({p.x - 2.1f, y - 1.6f, p.z + 4.6f}, {.06f, 1.5f, 1.4f}), brick());
        }
    });
    s.add(at({0, 0, 0}), block({0, -1.2f, -.2f}, {5.4f, 1.2f, 1.1f}), [=](Map& m, vec p) {  // footings
        vec q = p; q.x = repeat(p.x, B, 1);
        m.add(mn(box(q - vec{0, -1.75f, 0}, {1.05f, .32f, .7f}), box(q - vec{0, -.8f, 0}, {.30f, .8f, .42f})), concrete(0x9a958a));
    });
    // the load: down the middle, then over the beam to both sides (the share that moved grows as the cut opens)
    s.add(at({0, 0, .12f}), block({0, 6.5f, 0}, {B + .4f, 9.2f, .3f}), [=](Map& m, vec p) {
        vec mid[] = {{0, 15.4f, 0}, {0, 4.0f, 0}}, low[] = {{0, 4.0f, 0}, {0, -1.4f, 0}}, side[] = {{0, 3.75f, 0}, {B, 3.75f, 0}, {B, -1.4f, 0}};
        vec a{std::fabs(p.x), p.y, p.z};
        m.add(loadPath(p, mid, 2, .13f, t * 2.6f, .8f), glowing());
        if (share < .98f) m.add(loadPath(p, low, 2, .13f * (1 - share), t * 2.6f, .8f), glowing(0xe5383b));
        if (share > .02f) m.add(loadPath(a, side, 3, .13f * share, t * 2.6f, .8f), glowing());
    }).noShadow();
    // the man with the disc cutter
    vec bite{.30f, 1.55f, -.05f}; Pose j = standing(.30f); lookAt(j, {0, 1.15f, .8f});
    reach(j, 1, {-.16f, 1.12f, .50f}, {.3f, -1, 0}, {.3f, 0, 1}, {{.9f, .9f, .95f, 1}, .9f, .02f}); reach(j, 0, {.12f, 1.22f, .62f}, {-.2f, -1, 0}, {-.3f, 0, 1}, {{.9f, .9f, .95f, 1}, .9f, .02f});
    Clothes w; w.head = HARDHAT; w.hat = plain(0xf2b01e, .3f); w.top = cloth(0xe8621a); w.legs = cloth(0x2d3a50); w.gloves = true;
    addPerson(s, {1.25f, 0, .02f}, -PI / 2, j, w, 1.08f);
    s.add(at(bite), ball({.2f, 0, 0}, .45f), [=](Map& m, vec p) {
        m.add(cylY(p - vec{-.02f, 0, 0}, .19f, .006f), steel()); m.add(roundBox(p - vec{.24f, -.03f, 0}, {.16f, .06f, .07f}, .03f), plain(0xd9471c, .4f)); m.add(torusY(rotX(p - vec{.12f, .02f, 0}, PI / 2), .10f, .014f), iron()); });
    if (cut > 0 && cut < 1) sparks(s, bite + vec{-.05f, 0, .12f}, {-1.5f, 1.2f, 3.4f}, 90, 1.6f);
}
int main(int c, char** v) { return run(c, v); }
