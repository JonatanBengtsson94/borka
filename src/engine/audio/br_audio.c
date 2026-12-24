#include "borka_audio.h"
#include "pch.h"

#include "borka_log.h"
#include "br_audio.h"
#include "formats/br_flac.h"
#include "formats/br_wav.h"
#include "io/br_io.h"

static void cleanup(BrSound *sound) {
  if (sound) {
    if (sound->data)
      free(sound->data);
    free(sound);
  }
}

static bool execute_volume(const char *arguments, void *user_data) {
  (void)user_data;

  if (arguments[0] == '\0') {
    BR_LOG_INFO("volume = %d (min %d, max %d)", br_audio_get_volume(),
                BR_AUDIO_VOLUME_MIN, BR_AUDIO_VOLUME_MAX);
    return true;
  }

  char *end;
  long volume = strtol(arguments, &end, 10);
  if (end == arguments || *end != '\0') {
    BR_LOG_WARN("Invalid volume: \"%s\" is not a whole number", arguments);
    return false;
  }
  if (volume < BR_AUDIO_VOLUME_MIN || volume > BR_AUDIO_VOLUME_MAX) {
    BR_LOG_WARN("Invalid volume: %s is not between %d and %d", arguments,
                BR_AUDIO_VOLUME_MIN, BR_AUDIO_VOLUME_MAX);
    return false;
  }

  BR_LOG_INFO("volume = %ld (was %d)", volume, br_audio_get_volume());
  br_audio_set_volume(volume);
  return true;
}

bool br_audio_register_command(BrConsole *console) {
  assert(console);
  return br_console_register_command(
      console, "volume",
      "\"volume\" shows the volume, \"volume <0-100>\" sets it",
      execute_volume, NULL);
}

void br_sound_destroy(BrSound *sound) {
  // The mixer holds raw pointers to sounds, so any voice still playing this
  // one has to be stopped before the samples go away.
  br_sound_stop(sound);
  cleanup(sound);
}

BrSound *br_sound_create(const char *filepath) {
  assert(filepath);

  uint8_t *file_data = NULL;
  size_t file_size;
  file_data = br_file_read_all(filepath, &file_size);
  if (!file_data) {
    BR_LOG_ERROR("Failed to create sound, could not read file: '%s'", filepath);
    return NULL;
  }

  BrSound *sound = NULL;

#ifdef BR_AUDIO_SUPPORT_FLAC
  if (!sound && br_flac_can_load(file_data, file_size)) {
    sound = br_flac_load(file_data, file_size);
  }
#endif

#ifdef BR_AUDIO_SUPPORT_WAV
  if (!sound && br_wav_can_load(file_data, file_size)) {
    sound = br_wav_load(file_data, file_size);
  }
#endif

  free(file_data);

  if (!sound) {
    BR_LOG_ERROR(
        "Failed to create sound, unsupported or invalid audio format: '%s'",
        filepath);
    return NULL;
  }

  BR_LOG_DEBUG("Successfully loaded sound: '%s'", filepath);
  return sound;
}
