#include "sound.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <raylib.h>

#include "lmemory.h"

#define LE_SOUND_MAX_VOICES 8
#define LE_SOUND_MAX_STREAMS 8

typedef struct {
  Sound voices[LE_SOUND_MAX_VOICES];
  int voice_count;
  int next_voice;
  float volume;
  uint8_t flag_loaded;
} sound_slot;

typedef struct {
  AudioStream stream;
  uint8_t flag_open;
} stream_slot;

static bool ready;
static bool enabled = true;
static float master_volume = 1.0f;
static sound_slot *sounds;
static size_t sound_capacity;
static stream_slot streams[LE_SOUND_MAX_STREAMS];

static void apply_master_volume(void) {
  if (ready)
    SetMasterVolume(enabled ? master_volume : 0.0f);
}

int le_sound_init(void) {
  if (ready)
    return 1;
  InitAudioDevice();
  if (!IsAudioDeviceReady()) {
    TraceLog(LOG_WARNING, "SOUND: no audio device, running silent");
    return 0;
  }
  ready = true;
  apply_master_volume();
  return 1;
}

void le_sound_shutdown(void) {
  if (!ready)
    return;
  for (int i = 0; i < LE_SOUND_MAX_STREAMS; i++)
    le_sound_stream_close(i);
  for (size_t i = 0; i < sound_capacity; i++)
    le_sound_unload(i);
  free(sounds);
  sounds = NULL;
  sound_capacity = 0;
  CloseAudioDevice();
  ready = false;
}

int le_sound_is_ready(void) { return ready; }

static sound_slot *slot_for(le_sound_label label) {
  if (label >= sound_capacity) {
    size_t capacity = sound_capacity ? sound_capacity : 16;
    while (capacity <= label)
      capacity *= 2;
    sounds = le_realloc(sounds, sizeof *sounds * capacity);
    memset(sounds + sound_capacity, 0,
           sizeof *sounds * (capacity - sound_capacity));
    sound_capacity = capacity;
  }
  le_sound_unload(label);
  return &sounds[label];
}

static int clamp_voices(int voices) {
  if (voices < 1)
    return 1;
  return voices > LE_SOUND_MAX_VOICES ? LE_SOUND_MAX_VOICES : voices;
}

static void finish_slot(sound_slot *slot, int voices, float volume) {
  slot->voice_count = clamp_voices(voices);
  for (int v = 1; v < slot->voice_count; v++)
    slot->voices[v] = LoadSoundAlias(slot->voices[0]);
  slot->next_voice = 0;
  slot->volume = volume;
  slot->flag_loaded = 1;
}

int le_sound_load_file(le_sound_label label, const char *path, int voices,
                       float volume) {
  if (!ready)
    return 0;
  sound_slot *slot = slot_for(label);
  slot->voices[0] = LoadSound(path);
  if (!IsSoundValid(slot->voices[0])) {
    TraceLog(LOG_WARNING, "SOUND: could not load '%s'", path);
    return 0;
  }
  finish_slot(slot, voices, volume);
  return 1;
}

int le_sound_load_samples(le_sound_label label, const float *samples,
                          unsigned int frame_count, unsigned int sample_rate,
                          int voices, float volume) {
  if (!ready || frame_count == 0)
    return 0;
  short *pcm = le_malloc(sizeof(short) * frame_count);
  for (unsigned int i = 0; i < frame_count; i++) {
    float s = samples[i];
    s = s < -1.0f ? -1.0f : s > 1.0f ? 1.0f : s;
    pcm[i] = (short)lrintf(s * 32767.0f);
  }
  Wave wave = {.frameCount = frame_count,
               .sampleRate = sample_rate,
               .sampleSize = 16,
               .channels = 1,
               .data = pcm};
  sound_slot *slot = slot_for(label);
  slot->voices[0] = LoadSoundFromWave(wave);
  free(pcm);
  if (!IsSoundValid(slot->voices[0]))
    return 0;
  finish_slot(slot, voices, volume);
  return 1;
}

void le_sound_unload(le_sound_label label) {
  if (label >= sound_capacity || !sounds[label].flag_loaded)
    return;
  sound_slot *slot = &sounds[label];
  for (int v = 1; v < slot->voice_count; v++)
    UnloadSoundAlias(slot->voices[v]);
  UnloadSound(slot->voices[0]);
  *slot = (sound_slot){0};
}

void le_sound_play_ex(le_sound_label label, float pitch, float volume) {
  if (!ready || !enabled || label >= sound_capacity ||
      !sounds[label].flag_loaded)
    return;
  sound_slot *slot = &sounds[label];
  Sound s = slot->voices[slot->next_voice];
  slot->next_voice = (slot->next_voice + 1) % slot->voice_count;
  SetSoundPitch(s, pitch);
  SetSoundVolume(s, slot->volume * volume);
  PlaySound(s);
}

void le_sound_play(le_sound_label label) {
  le_sound_play_ex(label, 1.0f, 1.0f);
}

void le_sound_set_enabled(int on) {
  enabled = on != 0;
  apply_master_volume();
}

int le_sound_is_enabled(void) { return enabled; }

void le_sound_set_master_volume(float volume) {
  master_volume = volume < 0 ? 0 : volume > 1 ? 1 : volume;
  apply_master_volume();
}

float le_sound_get_master_volume(void) { return master_volume; }

int le_sound_stream_open(unsigned int sample_rate, le_sound_stream_fn fill) {
  if (!ready || !fill)
    return -1;
  for (int i = 0; i < LE_SOUND_MAX_STREAMS; i++) {
    if (streams[i].flag_open)
      continue;
    streams[i].stream = LoadAudioStream(sample_rate, 32, 1);
    if (!IsAudioStreamValid(streams[i].stream))
      return -1;
    SetAudioStreamCallback(streams[i].stream, fill);
    PlayAudioStream(streams[i].stream);
    streams[i].flag_open = 1;
    return i;
  }
  TraceLog(LOG_WARNING, "SOUND: too many streams");
  return -1;
}

void le_sound_stream_close(int stream) {
  if (stream < 0 || stream >= LE_SOUND_MAX_STREAMS ||
      !streams[stream].flag_open)
    return;
  StopAudioStream(streams[stream].stream);
  UnloadAudioStream(streams[stream].stream);
  streams[stream] = (stream_slot){0};
}

void le_sound_stream_set_volume(int stream, float volume) {
  if (stream < 0 || stream >= LE_SOUND_MAX_STREAMS ||
      !streams[stream].flag_open)
    return;
  SetAudioStreamVolume(streams[stream].stream, volume);
}
