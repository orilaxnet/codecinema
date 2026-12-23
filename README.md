# CodeCinema

**Short 3D films written as plain C++ and drawn on the CPU.** No GPU, no game engine, no 3D models, no textures, no image files: every person, hand, cloth, building and blade of grass is computed by the program.

![Five shots drawn by CodeCinema](docs/images/examples.png)

*Five shots: a gloved hand, a person before a set table, wind on an airfield, a cut column with its load path, a tower swaying over its damper.*

## Quick start

You need Linux, `clang++-18` and, to make a video file, `ffmpeg`.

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

## Writing a shot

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

## Speed

Processor seconds per frame, one thread, 720x1280, on a busy AMD EPYC server:

| grass_wind | tower_sway | column_cut | person_cloth | hand_object |
|---|---|---|---|---|
| 5.3 | 7.4 | 8.6 | 9.8 | 17.0 |

A minute of film at 30 frames a second is 1,800 frames, so roughly 3 to 9 processor hours. Divide by the number of free cores.

## Known limits

- Small dark specks can appear on cloth at the shoulder of a raised arm. Trees are flat and need 50 m of distance. Clear liquids, fire, arches and animals are missing.
- Tested only on Linux with clang 18.

## Layout

```
march/      codecinema.hpp (the engine), MANUAL.md, examples/, gallery.cpp, check.sh
docs/       pictures
```

`bash march/check.sh` compiles every example, draws a frame of each with one and with four threads, and compares them.

## Licence

Apache License 2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).
Inspired by [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt (MIT); no code from it is included.
