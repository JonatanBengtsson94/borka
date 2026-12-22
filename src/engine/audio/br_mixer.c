#include "pch.h"

#include "br_mixer.h"

void br_mixer_reset(BrMixer *mixer) {
  assert(mixer);

  memset(mixer, 0, sizeof(*mixer));
}

bool br_mixer_play(BrMixer *mixer, BrSound *sound, float volume, bool looping) {
  assert(mixer);
  assert(sound && sound->data);
  // br_mixer_mix() would never get through a looping voice without samples.
  assert(sound->size > 0);

  BrMixerVoice *free_voice = NULL;
  for (int i = 0; i < BR_MIXER_MAX_VOICES; i++) {
    if (!mixer->voices[i].active) {
      free_voice = &mixer->voices[i];
      break;
    }
  }

  if (!free_voice)
    return false;

  free_voice->sound = sound;
  free_voice->position = 0;
  free_voice->volume = volume;
  free_voice->looping = looping;
  free_voice->active = true;
  return true;
}

void br_mixer_stop(BrMixer *mixer, const BrSound *sound) {
  assert(mixer);

  // Would otherwise match the voices that have never been used.
  if (!sound)
    return;

  for (int i = 0; i < BR_MIXER_MAX_VOICES; i++) {
    if (mixer->voices[i].sound == sound)
      mixer->voices[i].active = false;
  }
}

// Sums every active voice into out and advances them. Samples are unsigned
// with 128 as silence, so they are mixed around that midpoint and clamped
// back into range.
void br_mixer_mix(BrMixer *mixer, uint8_t *out, uint32_t frames) {
  assert(mixer);
  assert(out);
  assert(frames <= BR_MIXER_MAX_FRAMES);

  int32_t mixed[BR_MIXER_MAX_FRAMES] = {0};

  for (int i = 0; i < BR_MIXER_MAX_VOICES; i++) {
    BrMixerVoice *voice = &mixer->voices[i];
    if (!voice->active)
      continue;

    // Looping voices wrap and carry on filling the same period, so the
    // seam does not leave a gap of silence behind.
    uint32_t filled = 0;
    while (filled < frames) {
      uint32_t remaining = voice->sound->size - voice->position;
      uint32_t count = frames - filled;
      if (count > remaining)
        count = remaining;

      for (uint32_t frame = 0; frame < count; frame++) {
        int32_t sample =
            (int32_t)voice->sound->data[voice->position + frame] - 128;
        mixed[filled + frame] += (int32_t)(sample * voice->volume);
      }

      voice->position += count;
      filled += count;

      if (voice->position >= voice->sound->size) {
        if (!voice->looping) {
          voice->active = false;
          break;
        }
        voice->position = 0;
      }
    }
  }

  for (uint32_t frame = 0; frame < frames; frame++) {
    int32_t sample = mixed[frame] + 128;
    if (sample < 0)
      sample = 0;
    else if (sample > 255)
      sample = 255;
    out[frame] = (uint8_t)sample;
  }
}
