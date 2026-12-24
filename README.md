# CodeCinema

**Short 3D films written as plain C++ and drawn on the CPU.** No GPU, no game engine, no 3D models, no textures, no image files: every person, hand, cloth, blade of grass and brush stroke is computed by the program.

![The Last Supper as clay figures and draped cloth, computed in C++](docs/images/last-supper-stage.png)

*Thirteen sculpted figures in simulated cloth, lit from the left. Made by [`atelier/examples/painting.cpp`](atelier/examples/painting.cpp).*

| | |
|---|---|
| ![A mason breaks a door through a painted wall](atelier/docs/images/wall.png) | ![A stone arch loses its key stone](atelier/docs/images/arch.png) |
| ![A brass gear train under a lamp](atelier/docs/images/machine.png) | ![A concrete beam just before it breaks](atelier/docs/images/beam.png) |

*Four examples of the `atelier` engine: a wall that breaks where it is struck, a falling arch, turning gears, a beam that cracks.*

![Five shots of the march engine](docs/images/examples.png)

*Five shots of the `march` engine: a gloved hand, a person before a set table, wind on an airfield, a cut column with its load path, a tower swaying over its damper.*

## Two engines

| | `march/` | `atelier/` |
|---|---|---|
| Idea | one header; you describe a shot at time *t* and it is ray marched | sharp light is traced in every frame, soft light is computed once and stored |
| Shapes | distance fields | sculpted triangle meshes, simulated cloth |
| Good at | hands, people, grass, sky, buildings, load paths, diagrams | light in rooms, stone, metal, wood, drapery, things that break and fall, dust |
| Speed | a frame in seconds | a frame in seconds, after the light of a scene was stored once |
| State | usable, five examples, full manual | usable, six examples, full manual; faces and walking are still plain |

They are separate programs and share no code.

## Quick start

You need Linux, `clang++-18` and, to make a video file, `ffmpeg`. `atelier` also needs a processor with AVX2.

```bash
# one frame of the airfield, 720x1280
clang++-18 -std=c++20 -O3 -march=native -pthread -I march -I march/examples march/examples/grass_wind.cpp -o grass
mkdir -p frames
./grass 45 45 720 1280 30 frames            # FROM TO WIDTH HEIGHT FPS OUTDIR -> frames/f00045.ppm

# two seconds of video
./grass 0 59 720 1280 30 frames
ffmpeg -framerate 30 -i frames/f%05d.ppm -pix_fmt yuv420p grass.mp4
```

`CODECINEMA_THREADS=4` sets the number of threads. The picture is the same, byte for byte, with any number.

```bash
# the other engine: a beam that breaks, one good frame
cd atelier && make -j4 && bin/beam --size 720x1280 --looks 3 6 --still 4.5
```

More in [`atelier/README.md`](atelier/README.md) and its manual, [`atelier/MANUAL.md`](atelier/MANUAL.md).

## Writing a shot with `march`

A film is one function. It is called for every frame and says what is there at that moment:

```cpp
#include "codecinema.hpp"
using namespace codecinema;

void scene(Shot& s, float t) {
    clearSky(s);                                              // light and air
    s.ground = soil();
    s.cam = look({4, 1.4f, 9}, {0, 1.5f, 0}, 40);             // eye, target, lens in degrees
    s.add(at({0, 1.5f, 0}, 0, .3f), block({0, 0, 0}, {1.2f, .3f, .3f}), [=](Map& m, vec p) {
        m.add(iBeam(p, {-1.1f, 0, 0}, {1.1f, 0, 0}, .3f, .2f, {0, 1, 0}), paintedSteel(0x8c3b2a, .4f));
    });
    addPerson(s, {1.25f, 0, .75f}, -2.2f, walking(6.3f * t), Clothes());
}
int main(int c, char** v) { return run(c, v); }
```

The engine adds soft shadows, contact shade, depth of field, motion blur, bloom, a film tone curve and grain. Included:

- **Light:** hazy sun, clear sky, low sun, overcast, warm studio, old room
- **Ground:** grass in wind, soil, asphalt, tiles, wood, concrete, water, a city from above, a cut through soil layers
- **Materials:** about 25, among them concrete, steel, glass, brick, plaster, cloth, skin, rubber and flaking paint, each with its own wear
- **People and hands:** poses, walking, reaching, looking, clothes, headwear; hands that touch a point or grip a bar
- **Structures:** columns, I-beams, trusses, cables, bolts, rebar cages, moving load paths, arrows, sway, buckling
- **Small things in the air:** dust, wind, spray, sparks

Everything is in [`march/MANUAL.md`](march/MANUAL.md), with a table "I want X, use Y" and the known traps.

## How `atelier` paints a wall

1. Thirteen bodies are modelled in clay: soft shapes melted together, then turned into meshes.
2. Real lengths of cloth fall over them in a cloth simulation; the folds come from gravity and bending.
3. The table is set, and the scene is lit like a painter's studio and seen in the perspective of the fresco.
4. The picture is painted again stroke by stroke, wide brushes first, small ones where it still differs.
5. The paint is aged: it fades, flakes and shows the plaster.

![The finished wall, painted and aged](docs/images/last-supper-painting.png)

The composition follows Leonardo da Vinci's *The Last Supper*, which is in the public domain. No photograph or scan of it is used.

## Speed

`march`, processor seconds per frame, one thread, 720x1280, on a busy AMD EPYC server:

| grass_wind | tower_sway | column_cut | person_cloth | hand_object |
|---|---|---|---|---|
| 5.3 | 7.4 | 8.6 | 9.8 | 17.0 |

`atelier`: 5.8 (beam), 12.7 (arch) and 16.8 (machine) processor seconds for a good frame of the same size.

A minute of film at 30 frames a second is 1,800 frames, so roughly 3 to 9 processor hours. Divide by the number of free cores.

## Known limits

- `march`: small dark specks can appear on cloth at the shoulder of a raised arm. Trees are flat and need 50 m of distance. Clear liquids, fire, arches and animals are missing.
- `atelier`: faces, hands and walking of people are plain; bodies fall as convex shapes; no water, fire or rising smoke.
- Tested only on Linux, with clang 18; `atelier` also with g++ 9.

## Layout

```
march/      codecinema.hpp (the engine), MANUAL.md, examples/, gallery.cpp, check.sh
atelier/    engine/ (tracer, stored light, clay, cloth, breaking, dust, brush), MANUAL.md, examples/, check.sh, film.sh
docs/       pictures
```

`march/check.sh` and `atelier/check.sh` build every example, draw a frame of each with one and with four threads, and compare them byte for byte.

## Licence

Apache License 2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).
Inspired by [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt (MIT); no code from it is included.
