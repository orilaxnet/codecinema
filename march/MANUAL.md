# codecinema API (march/codecinema.hpp)

One header, one function. You describe a shot at time t (camera, light, ground, objects, people, specks); the engine
draws it like film: soft shadows, contact shade, anti-aliased edges, lens blur, motion blur, bloom, grain.
Metres, y up, seconds, radians (the lens in degrees). Materials take `0xRRGGBB`; lights take linear `{r, g, b}`.

## A complete scene
```cpp
#include "codecinema.hpp"
#include "timing.hpp"        // S[i].t0, S[i].t1, S[i].text (spoken sentences), NS, VOICE_END, DURATION
using namespace codecinema;

void scene(Shot& s, float t) {
    if (t < S[1].t0) {                                    // ---- shot 1: a crane hook takes a beam
        float u = prog(t, 0, S[1].t0), lift = 1.5f * ease(u);
        s.cut = 0;                                        // a new number at every cut
        clearSky(s);                                      // 1. a light preset FIRST, then change single values
        s.air.skyline = .7f;
        s.ground = soil();                                // 2. the ground
        s.cam = move(look({4, 1.4f, 9}, {0, 1.5f, 0}, 40, .01f), look({3, 2, 7}, {0, 2.2f, 0}, 40, .01f), u);   // 3. the camera
        s.add(at({0, .4f + lift, 0}, 0, .3f), block({0, .6f, 0}, {1.2f, .9f, .3f}), [=](Map& m, vec p) {         // 4. objects: p is LOCAL
            m.add(iBeam(p, {-1.1f, 0, 0}, {1.1f, 0, 0}, .3f, .2f, {0, 1, 0}), paintedSteel(0x8c3b2a, .4f));
            m.add(cable(p, {-.8f, .15f, 0}, {0, 1.4f, 0}, .02f, .015f), steel());
            m.add(cable(p, {.8f, .15f, 0}, {0, 1.4f, 0}, .02f, .015f), steel());
        });
        Clothes w; w.head = HARDHAT; w.hat = plain(0xf2b01e, .3f); w.top = cloth(0xe8621a);
        Pose j = standing(); lookAt(j, {0, 1 + lift, 1.4f}); reach(j, 1, {-.3f, 1.6f, .3f}, {0, 0, 1}, {0, 1, 0}, OPEN);
        addPerson(s, {1.25f, 0, .75f}, -2.2f, j, w);      // 5. people
        return;
    }
    s.cut = 1;                                            // ---- shot 2: a hand on a cracked block
    float u = prog(t, S[1].t0, DURATION);
    warmStudio(s);
    s.ground = wood();
    s.cam = move(look({.12f, .16f, .42f}, {0, .05f, 0}, 34, .008f), look({.05f, .14f, .36f}, {0, .05f, 0}, 34, .008f), u);
    s.add(at({0, .04f, 0}), block({0, 0, 0}, {.07f, .041f, .05f}), [=](Map& m, vec p) { m.add(roundBox(p, {.07f, .04f, .05f}, .004f), concrete(0xa9a59b, .8f).sized(.15f)); });
    addHand(s, handTouching({.01f + .02f * u, .083f, .01f}, {-.7f, -.5f, -.2f}, {-.4f, -.9f, 0}, PRESS), skin(), cloth());
}
int main(int c, char** v) { return run(c, v); }
```
Real scenes: `march/examples/` (hand_object, person_cloth, grass_wind, column_cut, tower_sway), each one shot.

## Objects
`s.add(frame, bound, [=](Map& m, vec p) { m.add(distance, material); ... });`  capture with `[=]`, never `[&]`.
- frame: `at({x,y,z})`, `at(o, ax, ay, az)` (turned), `aim(o, up, face)` (local y along `up`). Move or turn an object
  with its FRAME, not inside the lambda: then its texture sticks to it and the motion blur is right.
- bound: `ball(centre, radius)` or `block(centre, half)`, in the frame. Everything you add must be inside it.
- `.noShadow()` after `add(...)` for diagrams. At most 64 objects: put things that stand together into one.
- `m.skip(d)`: "nothing within d metres" for a costly part inside an object, then do not evaluate that part.
- Shapes: `box(p, half)`, `roundBox(p, half, r)`, `sphere(p, r)`, `cylY(p, r, halfH)`, `bar(p, a, b, r)`, `bar(p, a, b, ra, rb)`
  (tapering), `torusY(p, R, r)`, `ellipsoid(p, radii)`. Join: `mn(a, b)`, soft `smin(a, b, k)`; cut: `mx(a, -b)`, soft `smax(a, -b, k)`.
- Repeat: `p.x = repeat(p.x, 3)` (every 3 m), `repeat(p.x, 3, 2)` (only cells -2..2). Turn a point: `rotX/rotY/rotZ(p, a)`.
- Noise: `noise(p)`, `fbm(p)` 0..1; `hash(i, j)`, `rnd(i, k)` fixed random numbers; `wander(t, k)` slow -1..1.

## Time and camera
- `prog(t, a, b)` 0..1; `ease`, `easeOut`, `easeIn`; `settle(t)` overshoots and rests; `bump01(p)` up and back.
- `look(eye, at, lens, aperture)`, `orbit(centre, r, h, angle, lens)`, `move(camA, camB, p)`. Lens 20 = long, 40 normal, 55 wide.
- `s.cam.aperture`: hand .008, person .014-.03, building 0. `s.cam.focus` in metres (default: the point looked at).
  `s.cam.shake` metres of hand-held wander (.02 for a person). The subject sits a little above the middle of the frame.

## Light and air (call the preset first: it resets light, air and film)
| preset | look |
|---|---|
| `hazySun(s)` | broken cloud, thin sun, bare trees on the horizon (default) |
| `clearSky(s)` | blue, hard sun: structures by day |
| `lowSun(s)` | warm, long shadows: towers |
| `overcast(s)` | flat white light |
| `warmStudio(s)` | soft box and rim light on a table that fades to dark: hands, small things |
| `oldRoom(s)` | window light on walls, needs its own walls |

Then: `s.light.key = unit({x,y,z})` (towards the light), `.keyColour`, `.rim`, `.hardness`, `.windows = 3.2` (light through tall
windows), `.pool` + `.poolAt` (a spot); `s.lamp(p, colour, reach)`; `s.air.fog`, `.clouds` 0..1, `.cloudTime = t`, `.treeLine`, `.skyline` 0..1;
`s.film.exposure`. The light stands in FRONT of the subject (`key.z > 0` when the camera is at +z) unless you want a silhouette.

## Ground
`s.ground =` `grass()`, `soil()`, `asphalt()`, `tiles()`, `wood()`, `concrete()`, `water()`, `city()` (seen from high up). `s.groundY` its height;
`s.wind`, `s.gust` move the grass; `s.hasGround = false` for none. `s.section = z`: the ground is cut away in front of z and
shows its layers (topsoil, fill, gravel sand, clay, rock); put footings and piles just in front of that plane.

## Materials
`concrete` `steel` `paintedSteel` `iron` `glass` `window` `water` `wood` `stone` `brick` `plaster` `cloth` `skin` `rubber` `leather` `flakingPaint`
`soil` `mud` `paper` `clay` `tiles` `hatch` `asphalt` `plain(colour, rough)` `glowing(colour, strength)`. All take a colour first.
- `.worn(0..1)` stains, rust, cracks (concrete > .4 cracks; plaster > .5 falls off its brick; flakingPaint, paintedSteel peel).
- `.sized(k)` the size of the grain: 1 life size, .1 on a hand-sized model, 2 for a coarse hatch on a building.
- Wood grain runs along local x. `window().with(facade<36, 15>)`: floors 3.6 m, panes 1.5 m.
- Your own marks: `void marks(Surf& s, vec p, vec n, float px) { if (...) s.colour = rgb(0x..); }` then `concrete().with(marks)`.

## I want X -> use Y
| I want | use |
|---|---|
| a hand holding, resting, open | `addHand(s, handAt(wrist, fingersTo, palmTo, CUP, right), skin())` with `CUP REST OPEN POINT PINCH PRESS` |
| two finger tips exactly on a point | `handTouching(point, fingersTo, palmTo, PRESS)` |
| a hand round a tool or rail | `handGripping(point, barDirection, fingersTo, barRadius)`; add the tool as an object at the same point |
| a glove, a sleeve | `addHand(s, h, rubber(0x1f648c))`; `addHand(s, h, skin(), cloth())` |
| a person | `addPerson(s, feet, yaw, pose, clothes, tall)`; yaw 0 looks at +z, `PI/2` at +x |
| poses | `standing(lean)`, `walking(phase, lean)` (phase = 6.3 * t, 1.3 m per 6.28), `sitting(seat)`; then `reach(j, side, point, palm, fingers, OPEN)`, `lookAt(j, point)`; side 0 = left (+x), 1 = right (-x); points in the person's frame |
| clothes | `Clothes w; w.head = HARDHAT / HEADSCARF / BERET / LONG_HAIR; w.robe = true; w.gloves = true; w.top = cloth(0x..)` |
| hanging cloth, curtain, banner | `hangingCloth(p, width, drop, folds, t, blow)`; top edge at y = 0 |
| scarf, flag tail, tape | `ribbon(p, points, n, halfWidth)` |
| columns, beams, slabs | `rect(p, a, b, w, d)`, `iBeam(p, a, b, depth, width, face)`, `tube`, `box` |
| truss, cable, bolts, bars | `truss(p, L, h, bays, r)`, `cable(p, a, b, sag, r)`, `bolts(p, nx, ny, pitch, r)` (faces +z), `rebarCage(p, hx, hy, hz, n, r, tie)` |
| a load on its way | `loadPath(p, points, n, r, t * speed, gap)` with `glowing()`, object `.noShadow()` |
| an arrow | `arrow(p, a, b, r)` with `glowing()`; red `glowing(0xe5383b)` for the danger |
| a cut face | give the material by position: `p.z > -.03f ? hatch() : concrete()` |
| a tower that sways | `p.x -= sway(p.y, H, top)` first in the lambda; `top = swing(t, period, amp, damp)` |
| a column that bows, a floor that falls | `p.x -= buckled(p.y - mid, half, amp)`; frame y minus `fallen(t - t0, drop)` |
| a town round it | object with `town(p, pitch, high, clear)`; `s.air.skyline`; `s.ground = city()` |
| dust, chaff, wind, spray, sparks | `dust`, `windBits`, `windLines`, `spray`, `sparks` (all take `s` first) |
| bare trees far away | `s.trees.push_back({{x, 0, z}, height})` |

## Traps
- Shapes outside their bound vanish or are cut flat. Too large a bound costs time. Give it 5-10 % air, no more.
- A distance must never be too LONG: bending, twisting, squeezing or noise deeper than a few cm needs `d * .8f` (holes in the
  picture, torn edges mean a smaller factor). `sway` over a slim tower is fine as it is.
- `s.detail` sets the reach of contact shade and the fineness of shadows; by itself it is the distance to the subject / 6. Set
  it when the thing that matters is much smaller or larger than that (tower 9, building with a man 1.6, hand by itself).
- No statics, no `rand()`, nothing remembered from an earlier frame: the engine runs `scene` twice per frame.
- `glass()` is seen through once; behind it other panes are not drawn. Building glass is `window()`.
- Trees are flat pictures: 50 m away or more. `city()` is a picture too: only from above 100 m.
- A camera that jumps without a new `s.cut` is caught when it jumps far, but a short jump will smear: change `s.cut`.
- Your own names: `S`, `NS`, `DURATION`, `VOICE_END` are taken; so are the function names above (`box`, `soil`, `look`, ...).
- Dark subject on a dark backdrop: raise `s.light.rimColour`, do not raise the exposure.

## Time per frame (processor seconds, one thread, 720x1280, AMD EPYC server while busy)
| example | s |
|---|---|
| hand_object (two gloves fill the frame) | 17.0 |
| person_cloth | 9.8 |
| column_cut | 8.6 |
| tower_sway | 7.4 |
| grass_wind | 5.3 |

A 60 s film at 30 fps is 1800 frames: at 9 s a frame about 4.5 processor hours. A request for 540x960 is drawn at 720x1280; `CODECINEMA_EXACT_SIZE=1` stops that.
Costs most: hands that fill the frame; sharp, busy backgrounds; every object a shadow ray crosses; `cells`, `fbm` inside a DISTANCE (use them in materials instead).
Check with `bash march/check.sh DIR` and `march/gallery.cpp` (all materials, members, people).
