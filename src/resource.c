#include "resource.h"

#include <raylib.h>

#include "lerror.h"
#include "lmemory.h"

#define MAX_CODEPOINTS 2048

le_resource_system_list le_resource_manager;

void le_resource_manager_reset(void) {
  if (le_resource_manager.systems) {
    for (size_t i = 0; i < le_resource_manager.count; i++) {
      le_resource_system_free(i);
    }
    free(le_resource_manager.systems);
  }

  le_resource_manager.systems = le_malloc(sizeof(le_resource_system) * 1);
  le_resource_manager.capacity = 1;
  le_resource_manager.count = 0;
}

le_resource_system_addr le_resource_system_create(void) {
  if (!le_resource_manager.systems) {
    le_resource_manager_reset();
  }

  if (le_resource_manager.capacity <= le_resource_manager.count) {
    size_t new_capacity = le_resource_manager.capacity * 2;
    le_resource_manager.systems = le_realloc(
        le_resource_manager.systems, sizeof(le_resource_system) * new_capacity);
    le_resource_manager.capacity = new_capacity;
  }

  le_resource_system_addr new_system_index = le_resource_manager.count;
  le_resource_system *sys =
      &le_resource_manager.systems[le_resource_manager.count];
  le_resource_manager.count++;
  sys->texture_list.textures =
      (le_resource_texture *)le_malloc(sizeof(le_resource_texture) * 1);
  sys->texture_list.textures[0] = (le_resource_texture){0};
  sys->texture_list.capacity = 1;
  sys->font_list.fonts =
      (le_resource_font *)le_malloc(sizeof(le_resource_font) * 1);
  sys->font_list.fonts[0] = (le_resource_font){0};
  sys->font_list.capacity = 1;
  return new_system_index;
}

void le_resource_system_free(le_resource_system_addr system_addr) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
    return;
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    LE_ERROR_CRITICAL("this resource system does not exist");
  }
  for (size_t i = 0; i < system->font_list.capacity; i++) {
    le_resource_font *font = &system->font_list.fonts[i];
    if (font->flag_is_loaded && font->flag_is_default_font) {
      UnloadFont(font->font);
    }
    *font = (le_resource_font){0};
  }
  if (system->font_list.fonts) {
    free(system->font_list.fonts);
    system->font_list.fonts = NULL;
  }
  for (size_t i = 0; i < system->texture_list.capacity; i++) {
    le_resource_texture *texture = &system->texture_list.textures[i];
    if (texture->flag_is_loaded) {
      UnloadTexture(texture->texture);
    }
    *texture = (le_resource_texture){0};
  }
  if (system->texture_list.textures) {
    free(system->texture_list.textures);
    system->texture_list.textures = NULL;
  }
}

void le_resource_texture_reserve(le_resource_system_addr system_addr,
                                 size_t capacity) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
    LE_ERROR_CRITICAL("this resource system does not exist");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    LE_ERROR_CRITICAL("this resource system does not exist");
  }

  if (capacity <= system->texture_list.capacity) {
    return;
  }
  size_t old_capacity = system->texture_list.capacity;

  system->texture_list.textures = (le_resource_texture *)le_realloc(
      system->texture_list.textures, sizeof(le_resource_texture) * capacity);
  system->texture_list.capacity = capacity;
  for (size_t i = old_capacity; i < capacity; i++) {
    system->texture_list.textures[i] = (le_resource_texture){0};
  }
}

void le_resource_texture_load(le_resource_system_addr system_addr, size_t label,
                              const char *file) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
    LE_ERROR_CRITICAL("this resource system does not exist");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    LE_ERROR_CRITICAL("this resource system does not exist");
  }

  if (system->texture_list.capacity <= label) {
    le_error_out_of_bounds("texture list");
    return;
  }
  le_resource_texture *texture = &system->texture_list.textures[label];
  texture->texture = LoadTexture(file);
  if (!texture->texture.id) {
    TraceLog(LOG_ERROR, "Tried to load %s as a texture", file);
    LE_ERROR_CRITICAL("Error: LoadTexture(file)");
  }
  texture->flag_is_loaded = 1;
}

void le_resource_font_reserve(le_resource_system_addr system_addr,
                              size_t capacity) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
    LE_ERROR_CRITICAL("this resource system does not exist");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    LE_ERROR_CRITICAL("this resource system does not exist");
  }

  if (capacity <= system->font_list.capacity) {
    return;
  }

  size_t old_capacity = system->font_list.capacity;
  system->font_list.fonts = (le_resource_font *)le_realloc(
      system->font_list.fonts, sizeof(le_resource_font) * capacity);
  system->font_list.capacity = capacity;
  for (size_t i = old_capacity; i < capacity; i++) {
    system->font_list.fonts[i] = (le_resource_font){0};
  }
}

void le_resource_font_load(le_resource_system_addr system_addr, size_t label,
                           const char *file) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
    LE_ERROR_CRITICAL("this resource system does not exist");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    LE_ERROR_CRITICAL("this resource system does not exist");
  }

  if (system->font_list.capacity <= label) {
    le_error_out_of_bounds("font list");
    LE_ERROR_CRITICAL("tried to load font with font_list.capacity <= label");
  }

  int codepoints[MAX_CODEPOINTS];
  int count = 0;

#define ADD_RANGE(start, end)                                                  \
  for (int cp = (start); cp <= (end) && count < MAX_CODEPOINTS; cp++) {        \
    codepoints[count++] = cp;                                                  \
  }

  // 1. Basic Latin / Printable ASCII (32 - 126)
  ADD_RANGE(0x0020, 0x007E);

  // 2. Latin-1 Supplement (160 - 255)
  // Includes: Ç, ç, Ö, ö, Ü, ü, Spanish (ñ, ¿, ¡), German (ä, ö, ü, ß),
  // French accents
  ADD_RANGE(0x00A0, 0x00FF);

  // 3. Latin Extended-A (256 - 383)
  // Includes: Turkish (Ğ, ğ, İ, ı, Ş, ş), Polish, Czech, Romanian, Baltic
  // letters
  ADD_RANGE(0x0100, 0x017F);

  // 4. Latin Extended-B (relevant subset: 384 - 591)
  // Additional European letters, African Latin alphabets, Romanian Ș/Ț commas
  ADD_RANGE(0x0180, 0x024F);

  // 5. Cyrillic Basic (1024 - 1151)
  // Covers Russian, Ukrainian, Belarusian, Bulgarian, Serbian, Macedonian
  // (А-я, Ё, ё, etc.)
  ADD_RANGE(0x0400, 0x047F);

  // 6. Cyrillic Supplement (1152 - 1279)
  // Additional Cyrillic letters used across Central Asian languages
  ADD_RANGE(0x0480, 0x04FF);

  // 7. General Punctuation & Common Symbols (8192 - 8303)
  // Quotes (“ ” ‘ ’), dashes (– —), bullets (•), ellipsis (…), etc.
  ADD_RANGE(0x2000, 0x206F);

  // 8. Currency Symbols (8352 - 8399)
  // Includes: Turkish Lira (₺: 0x20BA), Euro (€: 0x20AC), Ruble (₽: 0x20BD),
  // Pound (£), etc.
  ADD_RANGE(0x20A0, 0x20CF);

#undef ADD_RANGE

  le_resource_font *font = &system->font_list.fonts[label];
  font->font = LoadFontEx(file, 256, codepoints, count);
  if (GetFontDefault().texture.id == font->font.texture.id) {
    TraceLog(LOG_ERROR,
             "failed to load custom font, switching to default font");
    font->flag_is_default_font = 1;
  }
  font->flag_is_loaded = 1;

  SetTextureFilter(system->font_list.fonts[label].font.texture,
                   TEXTURE_FILTER_BILINEAR);
}
