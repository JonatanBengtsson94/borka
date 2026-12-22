#include "pch.h"

#include "audio/br_mixer.h"
#include "borka_audio.h"
#include "borka_log.h"
#include <alsa/asoundlib.h>
#include <pthread.h>

// Frames mixed and handed to the device per iteration. Also the period size,
// so writing blocks until the device has consumed roughly this much.
#define PERIOD_FRAMES BR_MIXER_MAX_FRAMES

// Periods the device buffers ahead, to survive scheduling jitter.
#define BUFFER_PERIODS 4

typedef struct {
  pthread_t thread;
  pthread_mutex_t mutex;
  bool initialized;
  bool shutdown;
  BrMixer mixer;
  snd_pcm_t *pcm;
} AudioThread;

static AudioThread audio_thread;

// --- INTERNAL HELPERS ---

static bool open_pcm() {
  const char *devices[] = {"pipewire", "pulse", "default", "hw:0,0"};

  for (int i = 0; i < 4; i++) {
    if (snd_pcm_open(&audio_thread.pcm, devices[i], SND_PCM_STREAM_PLAYBACK,
                     0) >= 0) {
      BR_LOG_INFO("Audio opened using device: '%s'", devices[i]);
      return true;
    }
    BR_LOG_DEBUG("Failed to open audio deviuce: '%s", devices[i]);
  }

  BR_LOG_ERROR("All audio device targets failed");
  return false;
}

// --- AUDIO THREAD ---

// The stream runs for as long as the audio system is up, carrying silence
// when nothing is playing. Keeping it running avoids stopping and restarting
// the device around every sound.
static void *audio_thread_func(void *arg) {
  (void)arg;
  uint8_t period[PERIOD_FRAMES];

  while (true) {
    pthread_mutex_lock(&audio_thread.mutex);
    if (audio_thread.shutdown) {
      pthread_mutex_unlock(&audio_thread.mutex);
      break;
    }
    br_mixer_mix(&audio_thread.mixer, period, PERIOD_FRAMES);
    pthread_mutex_unlock(&audio_thread.mutex);

    snd_pcm_sframes_t written =
        snd_pcm_writei(audio_thread.pcm, period, PERIOD_FRAMES);
    if (written < 0) {
      written = snd_pcm_recover(audio_thread.pcm, (int)written, 1);
      if (written < 0) {
        BR_LOG_ERROR("Failed to write to PCM: %s",
                     snd_strerror((int)written));
        break;
      }
    }
  }

  return NULL;
}

// --- PUBLIC API ---

bool br_audio_init() {
  pthread_mutex_init(&audio_thread.mutex, NULL);
  audio_thread.shutdown = false;
  br_mixer_reset(&audio_thread.mixer);

  snd_pcm_hw_params_t *params;

  if (!open_pcm()) {
    BR_LOG_ERROR("Failed to open pcm");
    return false;
  }

  if (snd_pcm_hw_params_malloc(&params) < 0) {
    BR_LOG_ERROR("Failed to allocate hw params");
    goto error;
  }

  snd_pcm_hw_params_any(audio_thread.pcm, params);

  if (snd_pcm_hw_params_set_access(audio_thread.pcm, params,
                                   SND_PCM_ACCESS_RW_INTERLEAVED) < 0) {
    BR_LOG_ERROR("Failed to set interleaved mode");
    goto error;
  }

  if (snd_pcm_hw_params_set_format(audio_thread.pcm, params,
                                   SND_PCM_FORMAT_U8) < 0) {
    BR_LOG_ERROR("Failed to set format");
    goto error;
  }

  if (snd_pcm_hw_params_set_channels(audio_thread.pcm, params,
                                     BR_AUDIO_CHANNELS) < 0) {
    BR_LOG_ERROR("Failed to set channels number");
    goto error;
  }

  if (snd_pcm_hw_params_set_rate(audio_thread.pcm, params,
                                 BR_AUDIO_SAMPLE_RATE, 0) < 0) {
    BR_LOG_ERROR("Failed to set rate");
    goto error;
  }

  snd_pcm_uframes_t period_size = PERIOD_FRAMES;
  if (snd_pcm_hw_params_set_period_size_near(audio_thread.pcm, params,
                                             &period_size, 0) < 0) {
    BR_LOG_ERROR("Failed to set period size");
    goto error;
  }

  snd_pcm_uframes_t buffer_size = PERIOD_FRAMES * BUFFER_PERIODS;
  if (snd_pcm_hw_params_set_buffer_size_near(audio_thread.pcm, params,
                                             &buffer_size) < 0) {
    BR_LOG_ERROR("Failed to set buffer size");
    goto error;
  }

  if (snd_pcm_hw_params(audio_thread.pcm, params) < 0) {
    BR_LOG_ERROR("Failed to install hw params");
    goto error;
  }

  BR_LOG_DEBUG("Audio buffer: %lu frames in periods of %lu",
               (unsigned long)buffer_size, (unsigned long)period_size);

  if (snd_pcm_prepare(audio_thread.pcm) < 0) {
    BR_LOG_ERROR("Failed to prepare pcm");
    goto error;
  }

  if (pthread_create(&audio_thread.thread, NULL, audio_thread_func, NULL) !=
      0) {
    BR_LOG_ERROR("Failed to create audio thread");
    goto error;
  }

  audio_thread.initialized = true;
  BR_LOG_INFO("Initialized audio system");
  snd_pcm_hw_params_free(params);
  return true;

error:
  snd_pcm_hw_params_free(params);
  return false;
}

void br_audio_shutdown() {
  if (!audio_thread.initialized)
    return;

  pthread_mutex_lock(&audio_thread.mutex);
  audio_thread.shutdown = true;
  pthread_mutex_unlock(&audio_thread.mutex);

  pthread_join(audio_thread.thread, NULL);
  pthread_mutex_destroy(&audio_thread.mutex);

  if (audio_thread.pcm) {
    snd_pcm_drop(audio_thread.pcm);
    snd_pcm_close(audio_thread.pcm);
  }

  snd_config_update_free_global();
  audio_thread.initialized = false;
}

static void start_voice(BrSound *sound, float volume, bool looping) {
  assert(sound && sound->data);
  // br_app_create() fails if audio can't start, so this is a call made
  // before br_audio_init() or after br_audio_shutdown().
  assert(audio_thread.initialized);

  // A looping voice would never advance through an empty sound.
  if (sound->size == 0) {
    BR_LOG_ERROR("Refusing to play a sound with no samples");
    return;
  }

  if (volume < 0.0f)
    volume = 0.0f;

  pthread_mutex_lock(&audio_thread.mutex);
  bool playing = br_mixer_play(&audio_thread.mixer, sound, volume, looping);
  pthread_mutex_unlock(&audio_thread.mutex);

  if (!playing) {
    BR_LOG_WARN("All %d voices are in use, dropping sound",
                BR_MIXER_MAX_VOICES);
    return;
  }

  BR_LOG_TRACE("Playing sound of %u samples at volume %.2f, looping: %d",
               sound->size, (double)volume, looping);
}

void br_sound_play(BrSound *sound) { start_voice(sound, 1.0f, false); }

void br_sound_play_at_volume(BrSound *sound, float volume) {
  start_voice(sound, volume, false);
}

void br_sound_play_looping(BrSound *sound, float volume) {
  start_voice(sound, volume, true);
}

void br_sound_stop(BrSound *sound) {
  if (!audio_thread.initialized)
    return;

  pthread_mutex_lock(&audio_thread.mutex);
  br_mixer_stop(&audio_thread.mixer, sound);
  pthread_mutex_unlock(&audio_thread.mutex);
}
