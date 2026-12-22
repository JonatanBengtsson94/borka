#include "pch.h"

#include "audio/br_audio.h"
#include "borka_log.h"

// TODO: Play sound. Starts anyway, so that games run without it.
bool br_audio_init() {
  BR_LOG_WARN("Sound is not supported on the web yet");
  return true;
}
void br_audio_shutdown() {}
void br_sound_play(BrSound *sound) { (void)sound; }
void br_sound_play_at_volume(BrSound *sound, float volume) {
  (void)sound;
  (void)volume;
}
void br_sound_play_looping(BrSound *sound, float volume) {
  (void)sound;
  (void)volume;
}
void br_sound_stop(BrSound *sound) { (void)sound; }
