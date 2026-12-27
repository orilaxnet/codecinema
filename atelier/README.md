# A small film engine in C++

**You write a scene as one short C++ file; the program draws it like film, on the processor.** No GPU, no image
files to load: every stone, wheel, garment and crack is computed. People start from one free body (CC0 data of MakeHuman, 8 MB, built in) and get
their age, face, hair, clothes and movement from a few numbers. About 1,700 (long) lines of engine, no library but the C++ standard one (a denoiser can be added, see below).

![A concrete beam under an even load, just before it breaks](docs/images/beam.png)

*`examples/beam.cpp`: a plain concrete beam on a knife edge and a roller. It sags along the elastic line, cracks run up from the tension side, one of them wins, the beam breaks. The sag is drawn about fifty times too large, as in a textbook.*

| | |
|---|---|
| ![A brass gear train under a lamp](docs/images/machine.png) | ![A stone arch loses its key stone](docs/images/arch.png) |
| `machine.cpp`: turning gears, a leaf spring that clicks over the teeth, metal, glass, a lamp that is switched on | `arch.cpp`: sun and sky; the key stone is pulled out, every stone falls, hits, splits and comes to rest |
| ![A mason breaks a door through a painted wall](docs/images/wall.png) | ![A clay pot turns on a table by a window](docs/images/first.png) |
| `wall.cpp`: a person at work, a wall that breaks where he strikes it, dust in sunbeams | `first.cpp`: the first scene of the manual, 15 lines |

![The Last Supper as a stage of clay and cloth](docs/images/painting.png)

*`painting.cpp`: thirteen robed figures after Leonardo's Last Supper, sculpted and draped by the program and seen from his vanishing point. A brush program then repaints this view and ages it; the wall above carries the result.*

![Eight people, each made from a few numbers](docs/images/faces.jpg)

![Six outfits in eight poses](docs/images/people.jpg)

*People: age, build, skin, hair and beard, expressions, hands that close on things, walking without sliding feet, clothes that find their folds again in every frame. `examples/people.cpp`.*

## Quick start

You need Linux, a processor with AVX2 and FMA, `make`, and `clang++` (tested with 18) or `g++` (tested with 9). `ffmpeg` only joins the frames to a film.

```bash
make -j4                                          # the engine and all examples
bin/first --draft --still 1 2.5                   # two moments, quickly -> out/f00030.png, out/f00075.png
bin/beam --size 720x1280 --looks 3 6 --still 4.5  # one good frame
./film.sh beam                                    # all frames in 1080x1920, then out/beam/beam.mp4
./check.sh                                        # does everything work here?
```

The first start of a scene stores its soft light in `cache/`; after that only the frames are drawn. Frames already there are kept, so a
film can be stopped and started again. The wall needs `bin/painting` once before it.

## A scene

```cpp
#include "../engine/engine.h"
struct Top : Scene {
  Thing* top;
  void build() override {                                            // once: shapes, materials, lights
    subject = .3f; space({-.6f, -.05f, -.6f}, {.6f, .6f, .6f});
    studio(); backdrop();
    top = moving(lathe({{0, 0}, {.01f, .02f}, {.09f, .10f}, {.09f, .12f}, {.012f, .14f}, {.012f, .22f}, {0, .22f}}), wood(0xa8703c)); }
  void at(float t) override {                                        // where everything is at time t
    top->pose = turnY(18 * t) * turnZ(.12f);
    cam = look({.4f, .4f, 1.2f}, {0, .1f, 0}, 30).open(.004f); } };
int main(int c, char** v) { Film f(c, v); f.add<Top>(0, 4, "top"); return f.run(); }
```

Save it as `scenes/top.cpp`, then `make bin/top && bin/top --still 1`. The whole interface is in [MANUAL.md](MANUAL.md), as a table
"I want X, use Y" with the known traps.

## How it works

1. **Soft light is traced once.** Light from the sky, windows and lamps, with its bounces, is followed from every corner of every still
   mesh and from a grid of points in the air, and stored. Stored light costs nothing per frame and cannot flicker.
2. **Sharp light is traced per frame.** Shadows of the sun and lamps, mirrors, glass, contact shade under moving things, lens and motion
   blur: a few rays per pixel, more only where they disagree, then a pass that calms the light and leaves the texture alone.
3. **Things break along real pieces.** A closed mesh is cut into rough, matching pieces. Whatever is let go falls as a rigid body,
   touches others, splits on a hard hit and comes to rest. Dust is a small fluid; it catches the light and throws none of its own.
4. **Shapes are plain meshes** from a few tools (box, lathe, extrude, sweep, clay that melts together), refined where light needs it.
5. **Same input, same bytes**, with any number of threads.

## Cleaner pictures
`./libs.sh && make`, then `--looks 2 6 --denoise --round-hair` in place of `--looks 3 6`: a little faster, with a sixth to two thirds of the error. It needs Intel's Open Image Denoise
(Apache 2.0), which `libs.sh` fetches; without it everything else works as ever.

## Speed

Seconds of processor time for one good frame (720x1280, `--looks 3 6`), on a busy AMD EPYC server with 4 threads:

| scene | processor | on the clock |
|---|---|---|
| `beam`, a studio | 5.8 | 2.6 |
| `arch`, sun and sky | 12.7 | 5.7 |
| `machine`, metal and glass under a lamp | 16.8 | 6.7 |

Added once at the first start of a scene: its soft light, from a few seconds (beam) to about 20 minutes of processor time (wall).

## Known limits

- People: folds are shallow and long hair does not swing; children still look a little like dolls; people do not feel tables, chairs or each other; a talking mouth does not follow real words.
- Bodies fall as convex shapes: a ring falls like a disc. They do not feel moving things or people.
- Glass casts no shadow and gathers no light. No water surface, fire or smoke that rises from heat.
- Stored light does not follow things that move; they get contact shade and sharp shadows instead.
- A frame in the middle of a breaking scene needs all steps before it (the steps are quick, the pictures are not drawn).
- The code is dense: long lines, few files. Read `engine/scene.h` first.
- Tested on Linux with clang 18; it also builds with g++ 9.

## Layout

```
engine/     the engine; a scene includes engine/engine.h only
examples/   seven scenes
people/     the free body data, packed, and how it was packed
tests/      every call of the manual in one scene, for check.sh
scenes/     yours
MANUAL.md   check.sh   film.sh   Makefile
```

## Licence

The body data in `people/` is CC0, see [NOTICE](NOTICE).

Apache License 2.0, see [LICENSE](LICENSE). Copyright 2026 orilaxnet.
