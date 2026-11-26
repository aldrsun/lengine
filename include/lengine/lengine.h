#ifndef LENGINE_H
#define LENGINE_H

/*
  le_manager_*_reset also clears generations.
    so lengine assumes nothing keeps le_*_addr once le_manager_*_reset is
  called.

*/

#include "address.h"
#include "animation.h"
#include "container.h"
#include "core.h"
#include "custom_data.h"
#include "event.h"
#include "file.h"
#include "gfx.h"
#include "keyboard.h"
#include "lerror.h"
#include "lmemory.h"
#include "mouse.h"
#include "renderer.h"
#include "resource.h"
#include "scene.h"
#include "sound.h"
#include "text.h"
#include "timer.h"
#include "ui.h"

#endif // LENGINE_H
