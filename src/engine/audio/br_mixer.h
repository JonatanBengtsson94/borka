#ifndef BR_MIXER_H
#define BR_MIXER_H

#include "borka_audio.h"
#include <stdbool.h>
#include <stdint.h>

// How many sounds can play at the same time.
#define BR_MIXER_MAX_VOICES 16

// Most frames br_mixer_mix() can produce at once.
#define BR_MIXER_MAX_FRAMES 512

typedef struct {
  BrSound *sound;
  uint32_t position; // Next sample of the sound to mix.
  float volume;
  bool looping;
  bool active;
} BrMixerVoice;

// Not thread safe: when an audio thread or callback does the mixing, the
// caller has to hold a lock around every call.
//
// Nothing here logs, because the logger blocks while its queue is full and
// that would make the audio thread wait for the lock.
typedef struct {
  BrMixerVoice voices[BR_MIXER_MAX_VOICES];
} BrMixer;

// Stops everything. Also needed once before a mixer is first used.
void br_mixer_reset(BrMixer *mixer);

// Returns false if every voice is busy. The sound must have samples, and has
// to stay alive until it has finished or been stopped. The volume is used as
// it is, so keeping it from being negative is up to the caller.
bool br_mixer_play(BrMixer *mixer, BrSound *sound, float volume, bool looping);

// Stops every voice playing the sound. Does nothing if the sound is NULL.
void br_mixer_stop(BrMixer *mixer, const BrSound *sound);

// Writes the next frames, at most BR_MIXER_MAX_FRAMES, to out and advances the
// voices. Without any active voice that is silence.
void br_mixer_mix(BrMixer *mixer, uint8_t *out, uint32_t frames);

#endif // BR_MIXER_H
