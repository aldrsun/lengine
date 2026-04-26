#include "scene.h"

#include <stdlib.h>

static int active_scene_id = 0;
static int scene_id_counter = 0;
static le_scene_list scene_list = {
  .scenes = NULL,
  .count = 0,
  .capacity = 0
};

int le_scene_create(void (*update)(float dt)) {
  if (!scene_list.scenes) {
    int start_capacity = 10;
    scene_list.scenes = (le_scene*)malloc(sizeof(le_scene) * start_capacity);
    scene_list.capacity = start_capacity;
  } else if (scene_list.count == scene_list.capacity) {
    scene_list.scenes = (le_scene*)realloc(scene_list.scenes, scene_list.capacity * 2);
    scene_list.capacity *= 2;
  }

  int new_id = scene_id_counter;
  scene_list.scenes[scene_list.count] = (le_scene){ new_id, update };
  scene_list.count ++;
  scene_id_counter ++;

  return new_id;
}

void le_scene_make_active(int le_scene_id) {
  active_scene_id = le_scene_id;
}

le_scene* le_scene_get_active() {
  for (int i = 0; i < scene_list.count; i ++) {
    if (scene_list.scenes[i].id == active_scene_id)
      return &scene_list.scenes[i];
  }
  return NULL;
}

void le_scene_clear() {
  free(scene_list.scenes);
}
