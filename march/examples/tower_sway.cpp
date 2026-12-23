// A tall tower leans in the wind; the ball hung near its top swings the other way and calms it. Sway drawn x40.
// STILL 20
#include "codecinema.hpp"
#include "timing.hpp"
using namespace codecinema;

void scene(Shot& s, float t) {
    const float H = 300, period = 3.4f;
    float top = 10 + swing(t, period, 13), ball_ = -swing(t - .35f, period, 4.2f);  // metres at the roof; the ball against it
    lowSun(s);
    s.air.skyline = 1; s.air.treeLine = 0; s.air.fog = .00030f; s.air.clouds = .5f;
    s.light.key = unit({-.62f, .34f, .60f}); s.wind = {1, 0, .1f};
    s.ground = city();
    s.cam = move(look({150, 235, 330}, {8, 212, 0}, 40), look({95, 262, 285}, {8, 226, 0}, 40), prog(t, 0, 5));
    s.detail = 9;
    s.lamp({ball_ + 10, 268, 42}, {3.2f, 2.6f, 1.9f}, 26);  // so the opened room reads

    s.add(at({0, 0, 0}), block({8, H * .5f + 14, 0}, {40, H * .5f + 16, 25}), [=](Map& m, vec p) {
        p.x -= sway(p.y, H, top);
        float half = 21 - 5 * smooth(120, 260, p.y) - .02f * p.y * .5f, notch = .8f * smooth(2.2f, 1.2f, std::fabs(repeat(p.y, 48)));  // it narrows; a belt every twelve floors
        vec q = p - vec{0, H * .5f, 0}; float body = roundBox(q, {half - notch, H * .5f, half - notch}, 2.5f) * .8f;
        float room = box(p - vec{0, 262, half * .55f}, {half - 3.5f, 17, half * .75f});              // cut open to show the ball
        m.add(smax(body, -room, .3f), room < .6f ? (std::fabs(p.z - half * .55f + half * .75f) < 1 ? concrete(0x8f8a80, .1f) : hatch(0xd9c9a8).sized(12)) : window(0x35505f).with(facade<40, 30>));
        m.add(bar(p, {0, H, 0}, {0, H + 26, 0}, .9f, .25f), paintedSteel(0xc9c4b8, .1f));
        // the damper: a ball of steel plates on eight ropes, with its pistons
        vec c{ball_, 257, half * .62f}, b = p - c; float r = 5.4f;
        m.add(len(b) - r + .16f * std::fabs(std::sin(b.y * 2.6f)), steel(0xe0952c).with([](Surf& s_, vec, vec, float) { s_.colour = rgb(0xe0952c); s_.metal = .2f; s_.rough = .3f; s_.shine = .15f; }));
        for (int k = 0; k < 4; k++) { float x = (k & 1 ? 4.6f : -4.6f), z = (k & 2 ? 3.4f : -3.4f); m.add(bar(p, {x, 279, c.z + z}, c + vec{x * .9f, 4, z * .9f}, .24f), steel()); }
        for (float x : {-1.f, 1.f}) m.add(bar(p, c + vec{x * 5, -5, 0}, {x * (half - 4), 247, c.z}, .55f), iron(0x5a5e66));
    });
    s.add(at({0, 0, 0}), block({0, 35, 0}, {620, 36, 620}), [=](Map& m, vec p) { m.add(town(p, 58, 62, 35), window(0x4a4a48).with(facade<36, 45>)); });
    // where it stood before the wind, and how far the top has gone
    s.add(at({0, 0, 22}), block({10, 306, 0}, {32, 5, 3}), [=](Map& m, vec p) { m.add(arrow(p, {0, 306, 0}, {top + (top > 0 ? 6.f : -6.f), 306, 0}, .9f), glowing()); }).noShadow();
    windLines(s, 26, {-10, 235, 40}, {150, 70, 40}, 70, .30f, 38);
}
int main(int c, char** v) { return run(c, v); }
