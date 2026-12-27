# Manual

You describe a scene in one C++ file; the engine draws it like film: soft light that is traced once and stored, sharp shadows and
mirrors per frame, haze and dust with beams, motion blur, lens blur. Metres, y up, seconds, radians (camera width in degrees).
Colours are `0xRRGGBB`. Needs clang++ or g++, make, a processor with AVX2 and FMA; ffmpeg only for the film.

## A complete scene (`examples/first.cpp`)
```cpp
// first.cpp - the small scene of the manual: a pot turns on a table by a window, then the camera cuts closer.
#include "../engine/engine.h"
struct First : Scene {
  Thing* pot;
  void build() override {
    subject = .4f; space({-1.5f, -.05f, -1}, {1.5f, 2.2f, 2});                       // size of what we look at; the box where things happen
    still(sheet({-1.5f, 0, -1}, {3, 0, 0}, {0, 2.2f, 0}), plaster(0xb9ad98));        // back wall
    still(sheet({-1.5f, 0, 2}, {0, 0, -3}, {0, 2.2f, 0}, [](V p) { return fabsf(p.z - .3f) < .5f && p.y > .7f && p.y < 1.8f; }), plaster(0xb9ad98)); // left wall with a hole
    window({-1.52f, .7f, .8f}, {0, 0, -1}, {0, 1.1f, 0}, V(9, 10, 12)); sun({-.8f, .55f, .15f});
    still(sheet({-1.5f, 0, 2}, {3, 0, 0}, {0, 0, -3}), tiles()); still(box({1.4f, .05f, .8f}, .004f).to(V(0, .475f, 0)), wood().relief(.4f));
    pot = moving(lathe(smooth({{0, 0}, {0, 0}, {.055f, 0}, {.055f, 0}, {.11f, .09f}, {.095f, .16f}, {.045f, .20f}, {.062f, .24f}, {.062f, .24f}, {.055f, .24f}, {.055f, .24f}, {.036f, .20f}, {.085f, .15f}, {.09f, .08f}, {0, .015f}, {0, .015f}})).of(stone(0xa8583a).sized(.12f).relief(.5f)) + sweep(curve({{.08f, .15f, 0}, {.16f, .17f, 0}, {.15f, .09f, 0}, {.08f, .06f, 0}}), .009f).of(stone(0xa8583a).sized(.12f).relief(.5f))); }
  void at(float t) override {
    pot->pose = shift(0, .5f, 0) * turnY(1.2f * t);
    cam = t < 2 ? mix(look({.5f, .95f, 1.5f}, {0, .6f, 0}, 34), look({.3f, .85f, 1.2f}, {0, .6f, 0}, 34), ease(t / 2)).open(.004f) : look({.25f, .72f, .6f}, {0, .62f, 0}, 34).open(.004f).cut(1); } };
int main(int c, char** v) { Film f(c, v); f.add<First>(0, f.end(4), "first"); return f.run(); }
```
```
make bin/first                                       # examples/NAME.cpp or scenes/NAME.cpp -> bin/NAME
bin/first --draft --still 1 2.5 --threads 2          # quick look at two moments -> out/f00030.png, out/f00075.png
bin/first --size 1080x1920 --looks 3 6 --out out/x   # all frames; files already there are kept, so it can be stopped and started again
./film.sh first --voice times.txt                    # all frames in 1080x1920, then out/first/first.mp4 (SOUND=voice.wav adds sound)
```
Options: `--size WxH`, `--still t t ..`, `--frames first last step`, `--looks a b` (rays per pixel, and how many more where they disagree; 3 6 is film,
6 14 a fine still), `--draft`, `--again` (draw even if the file is there), `--out DIR`, `--cache DIR`, `--threads n`, `--fps n`, `--voice FILE`,
`--list` (no pictures, only the list below).

**A cleaner picture in the same time:** `./libs.sh` once (fetches Open Image Denoise into `lib/`), `make`, then `--looks 2 6 --denoise` in place of `--looks 3 6`. Without `./libs.sh` all works as before,
only `--denoise` is missing. A program copied to another machine needs `lib/oidn` beside its `bin/`.
| switch | does |
|---|---|
| `--denoise` | rays spread evenly over pixel, lens, shutter and lamps, then the denoiser; hair and grass get up to `b` more rays, all else half of that; weaves and pores finer than the denoiser keeps are put back from the traced picture. `--denoise balanced` or `fast`: quicker, a little softer. `--denoise plain`: the library alone, too smooth for skin, cloth and hair |
| `--round-hair` | no corners in waves and curls; a close-up of wavy hair is drawn faster, tight curls take a little longer to prepare |
| `--times` | prints where the seconds of every frame went |
| `--raw`, `--layers` | for tests: no smoothing at all; light, colour, normals and so on beside each picture as `.npy` |

Not for films already half drawn: frames with and without `--denoise` look a little different.

## The three functions
| function | called | for |
|---|---|---|
| `build()` | once | shapes, materials, lights, people, what can break |
| `at(t)` | twice per frame (shutter open and shut) | where everything is: `thing->pose`, `cam`, `lamp->power`, `film`, `air`. Same `t`, same answer: remember nothing. The blur comes from the difference |
| `step(t, dt)` | 6 times per frame, in order from the start of the scene | things with a memory: `let_go`, `open`, `drive`, `puff`, `spray`. `if (now(2.5f))` is true once |

Set in `build()`: **`subject`** = size in metres of what we look at (hand .2, person 1, building 3 to 5). It sets the reach of contact shade, the size of dust
and `detail`. **`space(lo, hi)`** = the box where things happen; light for moving things, sun beams and dust live only there. Keep it tight.
`detail` = longest edge that carries stored light (default `subject / 10`); smaller = finer soft shadows, longer first start.

## Time
- `f.add<Scene>(t0, t1, "name")`: one line per place, times of the whole film. `f.end(8)`: end of the narration, 8 without one.
- `--voice FILE`: one sentence per line, `start end words`. In `main` `f.line(2).t0`, in a scene `line(2).t0`, `line(2).text`, `lines()`.
- A cut inside a scene: another camera with `.cut(n)`, a new number per shot. Without the number the jump smears.
- `prog(t, a, b)` 0..1 between two moments, `ease(x)` soft start and stop, `sstep(a, b, x)`, `mix(a, b, x)`.
- `look(eye, at, degrees)`, `.open(radius)` lens blur (hand .003, person .006, building 0 to .01), `.open(r, focus)`; `mix(camA, camB, x)` moves. In 9:16 `degrees` is across.

## The list
`bin/NAME --list --out DIR` writes `DIR/NAME.marks`, one event per line, times in seconds of the whole film:
`cut t shot`, `free t body` (let go), `hit t speed kg x y z` (m/s, metres), `split t pieces`, and for every frame `mark t x y distance seen name`:
x, y from 0 to 1 from the top left of the picture (outside 0..1 = out of the picture, -1 = behind the camera), seen = 1 if nothing stands in front.
Use hits for sounds, marks for labels that follow a thing. Give it the same `--size` as the film.

## I want X -> use Y
| I want | use |
|---|---|
| a block, board, tile | `box({w, h, d}, bevel)` centred. Always give a bevel (.002 to .02): edges catch light |
| a brick, rubble, field stone | `rough_box(size, rough 0..1, number)` |
| a rod, disc, coin | `cylinder(r, h, bevel, sides)` along y |
| a ball, an egg | `ball({rx, ry, rz})` |
| a pot, bottle, column, screw, knob | `lathe({{radius, y}, ...})` from bottom to top; go down again inside for a hollow vessel. `lathe(smooth({...}))` rounds the profile; a point given twice stays a corner |
| a plate with holes, gear, letter, arch stone | `extrude(outline, depth, bevel, {holes})` along z; outline = points against the clock; `circle(r, n, centre)`, `rect(w, h, centre)` |
| a pipe, rope, handle, wire, arm | `sweep(curve({points}), r0, r1)`; other section: `sweep(points, outline)` |
| a wall, floor | `sheet(corner, eu, ev, hole, cell)`; it faces `cross(eu, ev)`. `hole(V p)` true = left out (on the grid of `cell`, so make edges multiples of it) |
| ground, hills, a vault | `field(w, d, cell, [](float x, float z) { return y; })`; a ceiling: `.flipped()` |
| many of the same | `repeat(mesh, n, [](int i) { return shift(i * .3f, 0, 0) * turnY(i); })` |
| a body, a sack, melted and carved forms | `Clay c; c.k = .02f; c.ball(centre, radii).cone(a, ra, b, rb).block(centre, half, round).chain(points, r0, r1); c.ball(p, r, .01f, true)` (true cuts); `c.skin` = extra distance for wrinkles; `c.col` colour (with `vertex_paint()`); `c.mesh(grid)`, grid = size / 100 |
| any formula | `c.shape(centre, reach, [](V p) { return distance; })` |
| put it somewhere | `mesh.to({x, y, z})`, `mesh.to(shift(..) * turnY(a))`: right one first. `aim(p, y_axis, z_axis)` points local y along a direction |
| join, two materials in one thing | `a + b`; `a.of(brass) + b.of(oak)` |
| tint one copy, other part of the texture | `.tinted(V(.9f))`, `.shifted({.3f, 0, .7f})` |
| one texture over several pieces of a wall | `.here()` after placing |
| something still | `still(mesh, material)` |
| something that moves or turns | `Thing* t = moving(mesh, material)`; in `at`: `t->pose = shift(..) * turnZ(..)`, `t->show = false` |
| something that sways, waves, bends | in `at`: `t->bend = [=](V p) { p.x += .1f * p.y * p.y * sinf(time); return p; };` with p in the thing's own frame. It needs points to bend at: `moving(mesh.fine(.01f), m)` splits edges longer than .01 m. Example: the leaf spring in `machine.cpp` |
| the same small thing at many places | `scatter(mesh, material, {places})`, places = `vector<X>`: thousands of tufts, pebbles, bolts for the memory of one. They never move and falling things go through them. Differences between copies: call it 3 to 5 times with other meshes, or colour by place `s.p` in `look`. Example: grass in `arch.cpp` |
| a wall that breaks | `Rubble* w = breakable(closed_mesh, outside, inside, Cracks{pieces, rough}.at(point, 2.5f, .5f))` (`at`: pieces 2.5 times smaller within .5 m); thin slab: `.cut_through({1, 1, 0})`; `.chipped(.003f)` = metres that flake off open edges, 0 = clean cuts |
| cracks that all run one way | `.cut_through({1, .22f, 0})`: a small number makes the pieces long along that axis (here tall, so the cracks stand upright); 0 = not cut across at all |
| a wall or beam that bends before it breaks | in `at`: `w->bend = [=](V p) { return ...; };` as for a thing, p in the world. It moves all that is not let go; pieces stay stiff, so cracks open by themselves where it bends. `let_go` starts from the bent place. Example: `beam.cpp` |
| what falls together, what stays | `w->group({centres}, [](V c) { return c.y > 1; })`; false = stays for ever. `w->remove(fn)`: missing from the start |
| cracks run | in `step`: `w->open(point, radius, gap)` |
| a part falls | in `step`: `w->let_go(body, speed, spin)`; `w->nearest(p)` finds a body |
| stones, a heap, crates that fall | `Rubble* s = stones({meshes}, outside, inside, parts, rough)`; one body each, comes apart into `parts` on a hit faster than `s->strength` (m/s) |
| a stone pulled by a rope or hand | in `step`, every step: `s->drive(i, speed)`; its place: `s->body[i].x.at(local point from its centre)` |
| pieces that must not crumble when they hit | `w->strength = 99` |
| dust, a kick of earth | `puff(p, radius, amount .05...6, speed)`; `air.dust` = thickness of all dust; `rubble->dusty` |
| to ask where a body is | `w->place(i)`, `w->loose(i)` (let go?), `w->size()`; `w->density` kg/m3, `w->grip` friction of its bodies |
| chips, sparks of stone | `spray(p, direction, count, speed, size, {colours}, spread)` |
| sun in a room | `sun({towards})` + `window(corner, eu, ev, light)` for every opening (faces inwards, `light` about 13); walls need the hole |
| outdoors | `daylight({towards the sun}, clouds)`, `overcast(brightness)` |
| a lamp | `lamp(p, colour, brightness at 1 m, radius)`; `->shade(direction, degrees)` a cone; `->hidden()` no bulb to be seen; `->dims()` if `power` changes in `at` |
| a studio | `studio()`: big soft light left, cool rim right, at `subject` round the origin; add your own ground or `backdrop()` |
| a plain endless background | `backdrop(colour, behind)`: flat ground at height 0 that bends up `behind` subjects (1.2) behind the origin; with `studio()` it gives a model on pale paper, see `beam.cpp` |
| arrows, dimension lines, a load that grows | a `lathe` or `box` that is `moving`; stretch it with `bend`. See the arrows in `beam.cpp` |
| beams, haze | `air.haze` .005 room, .03 table lamp, .001 outdoors |
| brighter, harder | `film.exposure`, `film.contrast`, `film.bloom`, `film.vignette`, `film.tint`. `daylight` and `studio` set some of them: change them after that call |
| another sky | after `daylight` or `overcast`: `sky.top`, `sky.side`, `sky.ground`, `sky.clouds` 0..1 |
| words or sounds laid over the film | in `at`: `mark("key stone", point)`, then `bin/NAME --list` (seconds, draws nothing): see The list |
| people | the chapter People below |
| a person at work, older way | `Actor a;` as a member: `a.feet`, `a.turn` (0 looks at +z), `a.gaze`, `a.lean`, `a.face`, `a.wear`; `a.tool[RIGHT] = mesh` in the frame of the hand; `actors.push_back(&a)`; in `at`: `a.hand[RIGHT] = grip(point, along the bar, out of the palm)`; `a.fist[LEFT] = OPEN` or `FLAT`; `a.elbows[..]` where elbows point |
| a robed figure in one piece | `Dressed d = dress(Person)`; see `examples/painting.cpp`, which also turns a view into a painting |

## People
A person is made once in `build()` from a few numbers and led in `at()`, all of it anew every time (it remembers nothing). Whole example: `examples/people.cpp`.
```cpp
Human* ann;                                                             // a member of the scene
void build() override { ... Who w; w.age = 34; w.woman = 1; w.skin = 0xd9a582; w.hair = TIED_BACK; w.hair_colour = 0x4a2d1c; w.seed = 12;
  ann = person(w, Outfit(DRESS, 0x44606b)); }
void at(float t) override {
  ann->calm();                                                          // 1. a neutral face
  ann->walk({-2, 0, 0}, ann->before(chair, 0), t, 0, 3, 0);              // 2. one movement: it sets the whole pose
  ann->hand(RIGHT, grip(p, {0, 1, 0}, {.7f, 0, .7f}), HOLD_CUP, .038f); // 3. what differs from it: hands, elbows, bend
  ann->look(target).blinks(t).face("smile", .6f);                       // 4. look and face
  cup->pose = ann->palm(RIGHT); }                                       // 5. things in the hand follow it
```
**`Who`**: `age` 5 to 90; `woman` 0..1; `weight`, `muscle` 0..1 (.5 usual); `height` in metres (0 = usual); `african`, `asian` 0..1 shape of the bones, the rest is european; `skin`, `eyes`,
`hair_colour`; `seed` another number, another face; `character` 0 average face .. 1 as different as people are; `hair` = `SHORT_HAIR LONG_STRAIGHT LONG_WAVY TIGHT_CURLS TIED_BACK BALD_RIM SHAVED BOB`; `hair_length`
(1 = usual for the style); `grey`, `beard`, `moustache` 0..1; `shape = {{"nose-hump", .5f}, {"chin-width", -.4f}}` single traits, -1 to 1. Skin, wrinkles and brows come from age, sex and colour by themselves. No likeness of a real living person.

**`Outfit(top, colour, trousers, shoes)`**: top = `T_SHIRT SHIRT SWEATER JACKET WORK_JACKET WINTER_JACKET LONG_COAT OLD_COAT DRESS ROBE` (`OLD_COAT`: 17th century, with linen collar, cuffs, breeches, stockings). Add
`.with(hat, colour)` (`HELMET KNITTED_CAP BROAD_HAT FLAT_CAP HOOD`; `HOOD` puts up the hood of the winter jacket), `.belted(colour)`, `.mittens(colour)`, `.boots(colour)`, `.trimmed(colour)` (linen, fur), `.sleeves(0..1)`, `.longer(k)`.
Without an outfit: shirt and trousers. The cloth finds its folds again in every frame out of the pose alone.

| movement (sets the whole pose) | |
|---|---|
| `stand(place, turn, t)` | turn 0 looks at +z; with `t` it breathes and shifts its weight |
| `walk(from, to, t, t0, t1, turn_at_end)` | stands before t0 and after t1; planted feet do not slide; about 1.2 m in a second. `run(from, to, t, t0, t1)`: about 3.5 m in a second |
| `sit(seat, turn, t, down, floor)` | seat = middle of the front half of the seat, at its height; `down` 0..1 from standing to sitting; `floor` = height of the ground. Walk to `before(seat, turn)` first, then nothing jumps |
| `kneel(place, turn, both)`, `fall(centre, turn, t)` | on one knee or both; in the air with arms and legs out |

| after a movement | |
|---|---|
| `bend(forward, side, twist)`, `crouch(0..1)` | radians; more of it, added |
| `hand(side, frame, grip, size)` | `side` RIGHT or LEFT (its own). `frame` = the thing held: `grip(point, along the bar, out of the palm)`. `HOLD_BAR`, `HOLD_CUP`: the fingers close until they touch a round thing of radius `size`. `HOLD_SHEET`: a sheet in the x y plane of the frame, y away from the hand, z from the fingers to the thumb, `size` its thickness |
| `write(side, tip, towards_end, radius)` | holds a pen with its point on `tip`; `palm(side)` is then the pen: y from its point to its end |
| `reach(side, point, palm, fingers, grip)` | the palm on a point of a surface; `palm` = where it faces, `fingers` = where they point; grip `FLAT_HAND OPEN_HAND RELAXED FIST_HAND POINTING` |
| `point(side, target)` | the finger points at it, or touches it when it is within reach |
| `part(side, 0..1)` | after one of these: only so far on the way there. Raise it from 0 to 1 and the hand goes, opens and closes |
| `fingers(side, grip, size)`, `elbow(side, direction)` | a free hand; where the elbow points, own frame (default down, out, back) |
| `gesture(t, k)` | hands and head of somebody who talks |
| `look(point, head)` | eyes, and `head` 0..1 of the turn by head and neck |
| `at("head")`, `palm(side)`, `arm()`, `leg()` | where a joint is now (`head neck01 spine01 root upperarm01.R lowerarm01.R wrist.R upperleg01.R lowerleg01.R foot.R jaw`, `.L` left); the frame of what is held; lengths |
| `pose` | all numbers of the stance (`Stance` in `human.h`), if something is missing here |
| `show = false` | not there |

**Face**, all of it adds up: `face(name, 0..1)` with `neutral smile laugh surprise fear sad angry thinking disgust effort tired blink wink` and the mouth shapes `A E O U M F L`; `speak(t, loud, words)` a talking mouth;
`blinks(t)` now and then; `muscle(name, k)` one movement: LeftBrowDown RightBrowDown LeftOuterBrowUp RightOuterBrowUp LeftInnerBrowUp RightInnerBrowUp NoseWrinkler LeftUpperLidOpen RightUpperLidOpen LeftUpperLidClosed RightUpperLidClosed LeftLowerLidUp RightLowerLidUp LeftEyeDown RightEyeDown LeftEyeUp RightEyeUp LeftEyeturnRight RightEyeturnRight LeftEyeturnLeft RightEyeturnLeft LeftCheekUp RightCheekUp CheeksPump CheeksSuck NasolabialDeepener ChinLeft ChinRight ChinDown ChinForward lowerLipUp lowerLipDown lowerLipBackward lowerLipForward UpperLipUp UpperLipBackward UpperLipForward UpperLipStretched JawDrop JawDropStretched LipsKiss MouthMoveLeft MouthMoveRight MouthLeftPullUp MouthRightPullUp MouthLeftPullSide MouthRightPullSide MouthLeftPullDown MouthRightPullDown MouthLeftPlatysma MouthRightPlatysma TongueOut TongueUshape TongueUp TongueDown TongueLeft TongueRight TonguePointUp TonguePointDown; eye-left-closure eye-left-opened-up eye-left-slit eye-right-closure eye-right-opened-up eye-right-slit eyebrows-left-down eyebrows-left-extern-up eyebrows-left-inner-up eyebrows-left-up eyebrows-right-down eyebrows-right-extern-up eyebrows-right-inner-up eyebrows-right-up mouth-compression mouth-corner-puller mouth-depression mouth-depression-retraction mouth-elevation mouth-eversion mouth-open mouth-parling mouth-part-later mouth-protusion mouth-pursing mouth-retraction mouth-upward-retraction neck-platysma nose-compression nose-depression nose-left-dilatation nose-left-elevation nose-right-dilatation nose-right-elevation.
Change `k` with `prog(t, a, b)`: a smile needs .4 to .7 s, a turn of the head .5 to 1 s.

Traits for `Who.shape`, less .. more: cheek-bones cheek-inner cheek-trans cheek-volume chin-bones chin-cleft chin-height chin-jaw-drop chin-prognathism chin-prominent chin-width ear-flap ear-lobe ear-rot ear-scale ear-scale-depth ear-scale-vert ear-trans ear-wing eye-bag eye-bag-height eye-corner1 eye-corner2 eye-epicanthus eye-eyefold eye-eyefold-angle eye-height1 eye-height2 eye-height3 eye-push1 eye-push2 eye-scale eye-trans eyebrows-angle eyebrows-trans forehead-nubian forehead-scale-vert forehead-temple forehead-trans head-age head-angle head-back-scale-depth head-fat head-scale-depth head-scale-horiz head-scale-vert head-trans mouth-angles mouth-cupidsbow mouth-cupidsbow-width mouth-dimples mouth-laugh-lines mouth-lowerlip-ext mouth-lowerlip-height mouth-lowerlip-middle mouth-lowerlip-volume mouth-lowerlip-width mouth-philtrum-volume mouth-scale-depth mouth-scale-horiz mouth-scale-vert mouth-trans mouth-upperlip-ext mouth-upperlip-height mouth-upperlip-middle mouth-upperlip-volume mouth-upperlip-width neck-back-scale-depth neck-double neck-scale-depth neck-scale-horiz neck-scale-vert neck-trans nose-base nose-compression nose-curve nose-flaring nose-greek nose-hump nose-nostrils-angle nose-nostrils-width nose-point nose-point-width nose-scale-depth nose-scale-horiz nose-scale-vert nose-septumangle nose-trans nose-volume nose-width1 nose-width2 nose-width3. One way only, 0..1: chin-triangle ear-shape-pointed ear-shape-round ear-shape-square ear-shape-triangle head-diamond head-invertedtriangular head-oval head-rectangular head-round head-square head-triangular.

What to know: a person costs .1 to .3 s in every frame before drawing, and hair grows wider and sparser by itself when it is far away. Wrists bend about 70 degrees: when a hand looks broken, turn the frame about its bar or move the elbow. People do not feel tables,
chairs or each other: give `sit` the right height and put palms on the surface yourself. Long skirts rest on the seat, not on the floor. `space(...)` must hold the whole person, because their soft light comes from it. In a dark place eyes need a lamp in front, `->hidden()` is enough, for the wet light in them. The body, its shapes and skins are CC0 data of MakeHuman, see `NOTICE`; `Actor` in the table above is the older, simpler way to lead the same people.

## Small helpers
`V(x, y, z)` with `+ - *`, `len`, `norm`, `dot`, `cross`, `mix`; `hex(0xRRGGBB)` a colour as `V`; `clampf(x, 0, 1)`, `lum(c)`; `turnX turnY turnZ(angle)`, `shift(x, y, z)`, joined with `*`, the right one happens first.
`Rng r(seed); r.f(a, b)` random numbers that are the same in every run. A mesh of your own: `Mesh m; int a = m.add(p); m.tri(a, b, c); m.quad(a, b, c, d);` corners against the clock seen from outside,
`m.twoside = true` for leaves and paper, `m.bounds()`; see the grass in `arch.cpp`.

## Materials
`plain plaster stone concrete broken brick wood earth tiles metal cloth skin glass glowing vertex_paint`. The first number is the colour; `metal(colour, rough)`,
`tiles(colour, size)`, `glass(tint)`, `glowing(colour, strength)`.
- `.worn(0..1)` rubs edges bright and darkens hollows. `.sized(k)` size of the grain (.1 to .3 for things on a table). `.relief(k)`, `.rough(r)`, `.coloured(c)`, `.dusty(c)`.
- Every call gives a new material; the old one stays as it was.
- By position: `stone().look([](Surf& s, float px) { if (s.ref.y < .3f) s.alb *= .6f; })`. `s.ref` is the point in the frame where the mesh was made (or the world after
  `.here()`), `s.alb` colour, `s.rough`, `s.n` normal, `s.metal`, `s.edge` 1 sharp .. -1 hollow; `px` size of a pixel there: fade fine patterns with it.
- A picture on a surface: `const Tex* t = picture(...)`, then in `look`: `lay(s, t, u, v, px / width)`. Your own tiling texture: `tile(name, size, relief, f)`.
- Useful inside: `noise(p)`, `fbm(p, octaves)` 0..1, `h01(i, j)` fixed random number, `cells(x, y, seed)`.
- Wood grain runs along local x.

## Traps
- `Actor` and everything lambdas point to must be members or captured by value: `build()` ends long before drawing.
- `breakable`, `stones` need CLOSED meshes: box, lathe from axis to axis, extrude, clay. A `sheet` cannot break.
- Still things do not notice moving things in their stored light, only by contact shade and shadows. Something large that stands still for the whole scene: `still`.
- A lamp inside a closed shape is dark: put it in the opening of the shade. A bulb smaller than .01 m gives grainy highlights.
- Metal shows what is around it. In a dark place it is dark: add a large weak `lamp(..)->hidden()`; hidden lamps are seen in mirrors.
- Glass casts no shadow and throws no caustics. Liquids inside: a slightly smaller closed `still` mesh.
- A light that changes needs `->dims()`, otherwise only its direct part changes.
- The stored light is found again by its numbers (geometry, colours, lights). A changed `look` function is not noticed: delete `cache/NAME-*.light`.
- Things that rest exactly on a table at the same height flicker: lift them .0005 m.
- Frame 200 needs all steps before it: a late still of a breaking scene takes as long as the simulation.
- A long body on a narrow `still` support falls through it: against still things only the corners of a body are tested. Make the support with `stones()` and never let it go: bodies also meet edge against edge. See `beam.cpp`.
- Falling bodies are treated as convex: a ring falls like a disc. Bodies do not feel moving things or people.
