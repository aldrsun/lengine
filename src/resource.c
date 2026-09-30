#include "resource.h"
#include "lengine.h"

#include <raylib.h>

#define MAX_CODEPOINTS 2024

le_resource_system_list le_resource_manager;

void le_resource_manager_reset() {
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

le_resource_system_addr le_resource_system_create() {
  if (!le_resource_manager.systems) {
    le_resource_manager_reset();
  }

  if (le_resource_manager.capacity <= le_resource_manager.count) {
    size_t new_capacity = le_resource_manager.capacity * 2;
    le_resource_manager.systems =
        le_realloc(le_resource_manager.systems, sizeof(le_resource_system) * new_capacity);
    le_resource_manager.capacity = new_capacity;
  }

  le_resource_system_addr new_system_index = le_resource_manager.count;
  le_resource_system *sys =
      &le_resource_manager.systems[le_resource_manager.count];
  le_resource_manager.count++;
  sys->texture_list.count = 0;
  sys->texture_list.textures =
      (le_resource_texture *)le_malloc(sizeof(le_resource_texture) * 1);
  sys->texture_list.capacity = 1;
  sys->font_list.count = 0;
  sys->font_list.fonts =
      (le_resource_font *)le_malloc(sizeof(le_resource_font) * 1);
  sys->font_list.capacity = 1;
  sys->model_list.count = 0;
  sys->model_list.models =
      (le_resource_model *)le_malloc(sizeof(le_resource_model) * 1);
  sys->model_list.capacity = 1;
  return new_system_index;
}

void le_resource_system_free(le_resource_system_addr system_addr) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  for (size_t i = 0; i < system->model_list.count; i++) {
    UnloadModel(system->model_list.models[i].model);
  }
  if (system->model_list.models) {
    free(system->model_list.models);
  }
  for (size_t i = 0; system->font_list.count; i ++) {
    UnloadFont(system->font_list.fonts[i].font);
  }
  if (system->font_list.fonts) {
    free(system->font_list.fonts);
  }
  for (size_t i = 0; i < system->texture_list.count; i++) {
    UnloadTexture(system->texture_list.textures[i].texture);
  }
  if (system->texture_list.textures) {
    free(system->texture_list.textures);
  }
  free(system);
}

void le_resource_texture_reserve(le_resource_system_addr system_addr,
                                 size_t capacity) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (capacity <= system->texture_list.capacity) {
    return;
  }

  system->texture_list.textures = (le_resource_texture*)le_realloc(
      system->texture_list.textures, sizeof(le_resource_texture) * capacity);
  system->texture_list.capacity = capacity;
}

void le_resource_texture_load(le_resource_system_addr system_addr, size_t label,
                              const char *file) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (!system) {
    le_error_not_found("resource system");
    return;
  }
  if (system->texture_list.capacity <= label) {
    le_error_out_of_bounds("texture list");
    return;
  }
  system->texture_list.textures[label].texture = LoadTexture(file);
  TraceLog(LOG_DEBUG, "loaded texture.id = %zu",
           system->texture_list.textures[label].texture.id);
}

void le_resource_font_reserve(le_resource_system_addr system_addr,
                                 size_t capacity) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (capacity <= system->font_list.capacity) {
    return;
  }

  system->font_list.fonts = (le_resource_font*)le_realloc(
      system->font_list.fonts, sizeof(le_resource_font) * capacity);
  system->font_list.capacity = capacity;
}

void le_resource_font_load(le_resource_system_addr system_addr, size_t label,
                           const char *file) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (!system) {
    le_error_not_found("resource system");
    return;
  }
  if (system->font_list.capacity <= label) {
    le_error_out_of_bounds("font list");
    return;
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

  system->font_list.fonts[label].font =
      LoadFontEx(file, 256, codepoints, count);
  SetTextureFilter(system->font_list.fonts[label].font.texture,
                   TEXTURE_FILTER_BILINEAR);
  TraceLog(LOG_DEBUG, "loaded font.label = %zu", label);
}

void le_resource_model_reserve(le_resource_system_addr system_addr,
                               size_t capacity) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (!system) {
    le_error_not_found("resource system");
    return;
  }
  if (capacity <= system->model_list.capacity) {
    return;
  }
  system->model_list.models = (le_resource_model *)le_realloc(
      system->model_list.models, sizeof(le_resource_model) * capacity);
  system->model_list.capacity = capacity;
}
void le_resource_model_load(le_resource_system_addr system_addr, size_t label,
                            const char *file) {
  if (le_resource_manager.count < system_addr) {
    le_error_not_found("resource system");
  }
  le_resource_system *system = &le_resource_manager.systems[system_addr];
  if (!system) {
    le_error_critical("this resource system does not exist");
  }

  if (!system) {
    le_error_not_found("model system");
    return;
  }
  if (system->model_list.capacity <= label) {
    le_error_out_of_bounds("model list");
    return;
  }
  system->model_list.models[label].model = LoadModel(file);
}
