# CodeCinema

**Short 3D films written as plain C++ and drawn on the CPU.** No GPU, no game engine: stone, cloth, hair, grass and brush strokes are computed by the program. People start from one free body (CC0 data of MakeHuman) and are shaped by a few numbers.

![The Last Supper as clay figures and draped cloth, computed in C++](docs/images/last-supper-stage.png)

*Thirteen sculpted figures in simulated cloth, lit from the left. Made by [`atelier/examples/painting.cpp`](atelier/examples/painting.cpp).*

| | |
|---|---|
| ![A mason breaks a door through a painted wall](atelier/docs/images/wall.png) | ![A stone arch loses its key stone](atelier/docs/images/arch.png) |
| ![A brass gear train under a lamp](atelier/docs/images/machine.png) | ![A concrete beam just before it breaks](atelier/docs/images/beam.png) |

*Four examples: a wall that breaks where it is struck, a falling arch, turning gears, a beam that cracks.*

![Eight people, each made from a few numbers](atelier/docs/images/faces.jpg)

*People: age, build, skin, hair, expressions, clothes, walking.*

## What it does

- **Light:** sharp light is traced in every frame; soft light, with its bounces, is computed once and stored, so it costs nothing per frame and cannot flicker.
- **People:** age, build, skin, hair and beard, expressions, a talking mouth; hands that close on a cup, a bar or a pen; standing, walking, running, sitting, kneeling; clothes that find their folds again in every frame.
- **Things:** stone, metal, wood, glass, plaster and cloth; walls and beams that crack, break and fall; dust in sunbeams.
- **Control:** the same scene gives the same picture, byte for byte, with any number of threads.

## Quick start

You need Linux, a processor with AVX2 and FMA, `make` and `clang++` or `g++`; `ffmpeg` only to make a video file.

```bash
cd atelier && make -j4
bin/first --draft --still 1 2.5                   # two moments, quickly
bin/beam --size 720x1280 --looks 3 6 --still 4.5  # one good frame of a beam that breaks
./film.sh beam                                    # all frames, then out/beam/beam.mp4
```

More in [`atelier/README.md`](atelier/README.md) and the manual, [`atelier/MANUAL.md`](atelier/MANUAL.md), with a table "I want X, use Y" and the known traps.

## How it paints a wall

1. Thirteen bodies are modelled in clay: soft shapes melted together, then turned into meshes.
2. Real lengths of cloth fall over them in a cloth simulation; the folds come from gravity and bending.
3. The table is set, and the scene is lit like a painter's studio and seen in the perspective of the fresco.
4. The picture is painted again stroke by stroke, wide brushes first, small ones where it still differs.
5. The paint is aged: it fades, flakes and shows the plaster.

![The finished wall, painted and aged](docs/images/last-supper-painting.png)

The composition follows Leonardo da Vinci's *The Last Supper*, which is in the public domain. No photograph or scan of it is used.

## Speed

5.8 (beam), 12.7 (arch) and 16.8 (machine) processor seconds for a good frame of 720x1280 on a busy AMD EPYC server. A minute of film at 30 frames a second is 1,800 frames, so roughly 3 to 9 processor hours. Divide by the number of free cores.

## Cleaner pictures

`./libs.sh && make`, then `--looks 2 6 --denoise --round-hair`. It uses Intel's Open Image Denoise, which is fetched, not included; without it everything else works.

## Known limits

- Folds are shallow, long hair does not swing, children look a little like dolls; bodies fall as convex shapes; no water, fire or rising smoke.
- Tested only on Linux, with clang 18 and g++ 9.

## Help

Help is welcome: see [`CONTRIBUTING.md`](CONTRIBUTING.md) for what is needed most.

## Layout

```
atelier/    engine/ (tracer, stored light, people, clay, cloth, breaking, dust, brush), people/ (free body data), MANUAL.md, examples/, check.sh, film.sh
docs/       pictures
```

`atelier/check.sh` builds every example, draws a frame of each with one and with four threads, and compares them byte for byte.

## Licence

Apache License 2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).
Inspired by [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt (MIT); no code from it is included.
