# Simple Game/Visual Application Framework -> Engine

Under development, even this README.md...

It was using raw pointers for arrays, and creating/removing an element was using manual memory management per module. I am rewriting modules to use a generic pool, lpool ("lpool.h"). scene, ui, timer, animation and renderer is finished, and they should not contain much bugs. Other parts - I do not trust yet (will be updated soon).

Uses https://github.com/raysan5/raylib for rendering (...will not use raylib for text rendering in the future, which have low rasterization quality on purpose)

## Third-party libraries

lengine uses [raylib](https://github.com/raysan5/raylib), [HarfBuzz](https://github.com/harfbuzz/harfbuzz), [FreeType](https://freetype.org) and [Clay](https://github.com/nicbarker/clay). Clay is bundled as `include/lengine/clay.h`. The other three are linked from the system. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for versions and licenses. The full license texts are in [`licenses/`](licenses/).

Portions of this software are copyright © 2023 The FreeType Project (www.freetype.org). All rights reserved.
