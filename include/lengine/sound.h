#ifndef LE_SOUND_H
#define LE_SOUND_H

#include <stddef.h>

typedef size_t le_sound_label;

typedef void (*le_sound_stream_fn)(void *buffer, unsigned int frames);

int le_sound_init(void);
void le_sound_shutdown(void);
int le_sound_is_ready(void);

int le_sound_load_file(le_sound_label label, const char *path, int voices,
                       float volume);
int le_sound_load_samples(le_sound_label label, const float *samples,
                          unsigned int frame_count, unsigned int sample_rate,
                          int voices, float volume);
void le_sound_unload(le_sound_label label);

void le_sound_play(le_sound_label label);
void le_sound_play_ex(le_sound_label label, float pitch, float volume);

void le_sound_set_enabled(int enabled);
int le_sound_is_enabled(void);
void le_sound_set_master_volume(float volume); // 0 to 1
float le_sound_get_master_volume(void);

int le_sound_stream_open(unsigned int sample_rate, le_sound_stream_fn fill);
void le_sound_stream_close(int stream);
void le_sound_stream_set_volume(int stream, float volume);

#endif // LE_SOUND_H
