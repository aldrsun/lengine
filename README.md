# Simple Game/Visual Application Framework -> Engine

Under development, even this README.md...

It was using raw pointers for arrays, and creating/removing an element was using manual memory management per module. I am rewriting modules to use a generic pool, lpool ("lpool.h"). ui, timer, animation and renderer is finished, and they should not contain much bugs. Other parts - I do not trust yet.

Uses https://github.com/raysan5/raylib for rendering (...will not use raylib for text rendering in the future, which have low rasterization quality on purpose)
