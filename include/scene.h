#ifndef SCENE_H
#define SCENE_H

typedef struct {
  int id;
  void (*update)(float dt);
} le_scene;

typedef struct {
  le_scene *scenes;
  int count;
  int capacity;
} le_scene_list;

int le_scene_create(void (*update)(float dt));
void le_scene_make_active(int le_scene_id);
le_scene* le_scene_get_active();
void le_scene_clear();

#endif // SCENE_H
