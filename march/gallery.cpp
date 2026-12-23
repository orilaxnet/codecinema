// Every material on a ball-and-block, for checking changes to the engine by eye. Frame 0: twenty materials; frame 30:
// glass, water, steel members, bolts, truss, cable, rebar, trees; frame 60: people and hands.
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

void scene(Shot& s, float t) {
    if (t < .9f) {
        s.cut = 0; warmStudio(s); s.air.fade = 0; s.light.top = s.light.top * 1.3f; s.ground = plain(0x3a3835, .8f); s.detail = .6f;
        s.cam = look({0, 5.6f, 11.5f}, {0, 1.9f, -.6f}, 37);
        const Mat all[] = {concrete(), concrete(0xa9a59b, .8f), steel(), paintedSteel(), paintedSteel(0x3f6f8c, .7f), iron(), wood(), stone(), brick(), plaster(), plaster(0xb9a988, .7f), cloth(), leather(0x6b3a20), flakingPaint(0x2f6f6a), soil(), clay().sized(3), mud().sized(6), paper(), tiles(), hatch().sized(2)};
        for (int i = 0; i < 20; i++) {
            Mat m = all[i]; vec c{(i % 4 - 1.5f) * 1.45f, 0, 2.2f - 1.65f * (i / 4)};
            s.add(at(c, 0, .5f), block({0, .6f, 0}, {.62f, .68f, .62f}), [=](Map& h, vec p) { h.add(mn(roundBox(p - vec{0, .25f, 0}, {.5f, .25f, .5f}, .03f), sphere(p - vec{0, .86f, 0}, .38f)), m); });
        }
        return;
    }
    if (t < 1.9f) {
        s.cut = 1; clearSky(s); s.ground = water(); s.air.treeLine = 1; s.cam = look({3.5f, 2.2f, 11}, {0, 1.7f, 0}, 42); s.detail = 1;
        s.add(at({0, 0, 0}), block({0, .1f, -.6f}, {3.4f, .22f, 1.6f}), [=](Map& m, vec p) { m.add(roundBox(p - vec{0, .1f, -.6f}, {3.3f, .2f, 1.5f}, .02f), concrete()); });
        s.add(at({0, 0, 0}), block({0, 2.2f, -.5f}, {3.2f, 2.3f, 1.4f}), [=](Map& m, vec p) {
            m.add(iBeam(p, {-2.4f, .3f, 0}, {-2.4f, 3.6f, 0}, .4f, .3f, {1, 0, .4f}), paintedSteel()); m.add(iBeam(p, {-2.6f, 3.8f, 0}, {2.6f, 3.8f, 0}, .4f, .3f, {0, 1, 0}), paintedSteel());
            m.add(box(p - vec{-1.2f, 3.8f, .16f}, {.45f, .19f, .012f}), steel(0x9a9c9a)); m.add(bolts(p - vec{-1.2f, 3.8f, .172f}, 6, 2, .14f, .032f), steel(0x8a8c8a));
            m.add(truss(p - vec{0, 2.9f, -1.2f}, 5.6f, .8f, 6, .05f), paintedSteel(0x3f6f8c)); m.add(cable(p, {-2.4f, 3.4f, .3f}, {2.4f, 3.4f, .3f}, .7f, .02f), steel());
            m.add(box(p - vec{1.5f, .55f, 0}, {.36f, .25f, .36f}), concrete()); m.add(rebarCage(p - vec{1.5f, 1.3f, 0}, .28f, .75f, .28f, 4, .018f), steel(0x8a5a3a, .6f).worn(.8f)); });
        s.add(at({-.5f, .3f, .4f}), block({0, .7f, 0}, {.6f, .72f, .1f}), [=](Map& m, vec p) { m.add(box(p - vec{0, .7f, 0}, {.55f, .7f, .01f}), glass()); });
        s.trees.push_back({{-9, 0, -14}, 9}); s.trees.push_back({{8, 0, -22}, 12}); spray(s, {3.6f, .05f, 1.2f}, {.3f, 4, .5f}, 80, .5f);
        return;
    }
    s.cut = 2; hazySun(s); s.light.key = unit({-.5f, .5f, .7f}); s.ground = soil(); s.cam = look({0, 1.75f, 4.6f}, {0, .95f, 0}, 34);
    Clothes a, b, c; a.head = LONG_HAIR; a.top = cloth(0xb8a27a); b.head = HARDHAT; b.hat = plain(0xf2b01e, .3f); b.top = cloth(0xe8621a); c.top = cloth(0x4a5a44);
    Pose sit = sitting(), wave = standing(); reach(wave, 0, {.34f, 1.62f, .1f}, {0, 0, 1}, {0, 1, 0}, OPEN); reach(wave, 1, {-.25f, 1.15f, .42f}, {1, 0, 0}, {.1f, 0, 1}, POINT);
    addPerson(s, {-.72f, 0, .1f}, .3f, sit, a); addPerson(s, {0, 0, 0}, .05f, wave, b); addPerson(s, {.75f, 0, -.1f}, -.35f, standing(), c);
    s.add(at({-.72f, 0, .1f}, 0, .3f), block({0, .22f, -.05f}, {.25f, .23f, .2f}), [=](Map& m, vec p) { m.add(roundBox(p - vec{0, .21f, -.05f}, {.23f, .21f, .18f}, .02f), wood()); });
    addHand(s, handGripping({.13f, 1.40f, 3.6f}, {1, .25f, 0}, {.1f, 1, -.35f}, .014f), skin(), cloth(0x44566f)); s.add(aim({.13f, 1.40f, 3.6f}, {1, .25f, 0}), ball({0, 0, 0}, .22f), [=](Map& m, vec p) { m.add(cylY(p, .014f, .2f), steel()); });
    addHand(s, handAt({-.15f, 1.31f, 3.6f}, {.2f, 1, 0}, {.2f, 0, -1}, REST, false), skin());
}
int main(int c, char** v) { return run(c, v); }
