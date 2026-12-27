# Help is welcome

Bug reports, questions, pictures you made and pull requests are all welcome. For anything larger than a day of work, please open an issue first.

## Where help is needed most

| what | why it matters |
|---|---|
| **Drawing on a graphics card** | 80 to 95 % of a frame is following rays. Tracing alone on the card gains little; the shading in `atelier/engine/render.h` has to go there too |
| **Hair and long clothes that swing** | they follow the body today and have no memory of the frame before |
| **Falling bodies** | shapes fall as convex pieces: no hollow bodies, ropes or joints |
| **Water, fire, rising smoke** | not there at all |
| **Children's faces** | they still look a little like dolls |
| **macOS, Windows, other processors** | tested only on Linux with AVX2 and FMA |

## Rules of the engine

1. **Same input, same bytes**, with any number of threads. A new feature may change pictures only behind a switch.
2. Before a pull request: `cd atelier && ./check.sh`. It must end with `ALL GOOD`.
3. New libraries are optional and fetched, never copied in. Only Apache-2.0, MIT, BSD, zlib or CC0. Name them in `atelier/NOTICE`.
4. No data, models or pictures whose licence is unclear.
5. If it claims to be faster or better, show the numbers: machine, scene, seconds, and the error against a picture with many rays.

By sending a change you agree that it is published under the Apache License 2.0.
