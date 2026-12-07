# Third-party notices

lengine uses the libraries below. Their full license texts are in [`licenses/`](licenses/).

| Library | Version | License | How lengine uses it | License text |
|---|---|---|---|---|
| [raylib](https://github.com/raysan5/raylib) | 6.0 | zlib | Linked (pkg-config `raylib`) | [`licenses/raylib.txt`](licenses/raylib.txt) |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) | 8.3.0 | "Old MIT" | Linked (pkg-config `harfbuzz`) | [`licenses/harfbuzz.txt`](licenses/harfbuzz.txt) |
| [FreeType](https://freetype.org) | 2.13.2 | FreeType License (FTL) | Linked (pkg-config `freetype2`) | [`licenses/freetype-FTL.txt`](licenses/freetype-FTL.txt), [`licenses/freetype-LICENSE.txt`](licenses/freetype-LICENSE.txt) |
| [Clay](https://github.com/nicbarker/clay) | 0.14 (commit `139802b`) | zlib | Bundled as `include/lengine/clay.h` | [`licenses/clay.txt`](licenses/clay.txt) |

The versions listed are the ones lengine is currently built against.

## Clay

`include/lengine/clay.h` is the only third-party source file in this repository. It is Clay's
`clay.h` from commit [`139802baaa14`](https://github.com/nicbarker/clay/blob/139802baaa14/clay.h),
reformatted with this project's `.clang-format`. Apart from the formatting, the code is unchanged.
Clay's license notice is kept at the end of the file.

## FreeType

FreeType is dual-licensed under the FreeType License (FTL) and the GNU GPL v2. lengine uses it
under the FTL. The FTL requires software that uses FreeType to credit it in its documentation:

> Portions of this software are copyright © 2023 The FreeType Project (www.freetype.org).
> All rights reserved.

## Distributing programs built with lengine

This repository contains only lengine's sources and the Clay header. raylib, HarfBuzz and FreeType
are not included: they are linked from the system. If you ship a binary that contains them, for
example by linking statically or bundling the shared libraries, include their license texts and
the FreeType credit above with it. raylib itself bundles other libraries (GLFW, miniaudio, stb and
others) under their own licenses. Their texts are in raylib's
[`src/external`](https://github.com/raysan5/raylib/tree/master/src/external) directory.
