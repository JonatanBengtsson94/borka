#include "pch.h"

#include "audio/br_audio.h"
#include "audio/br_mixer.h"
#include "borka_log.h"
#include <emscripten/emscripten.h>
#include <emscripten/eventloop.h>

#define BLOCK_FRAMES BR_MIXER_MAX_FRAMES

// How far ahead to queue blocks, to survive slow frames. New sounds are heard
// after about this long.
#define QUEUE_FRAMES (BLOCK_FRAMES * 4)

// Has to be well below the length of the queue, which is about 93 ms.
#define QUEUE_INTERVAL_MS 20

// Gives the first block time to reach the browser's audio thread. If it started
// late, it would overlap with the second one.
#define START_DELAY_FRAMES 256

typedef struct {
  bool initialized;
  bool running;
  int timer;
  double next_frame; // Where the next block starts, on the context's clock.
  BrMixer mixer;
} WebAudio;

static WebAudio web_audio;

// Most browsers keep audio suspended until the player has pressed a key or
// clicked. Not every key counts, so ask again on each of them. Audio is also
// suspended while the page is hidden, since the main loop is not running then.
EM_JS(bool, audio_open, (int sample_rate), {
  if (!globalThis.AudioContext) return false;

  const context = new AudioContext({sampleRate : sample_rate});
  Module.audioContext = context;

  // Not skipped when the state is "running": it can be out of date just after
  // suspending, and iOS sometimes reports it for a context that has stopped.
  const resume = () => {
    if (!document.hidden) context.resume().catch(() => {});
  };
  for (const type of ["keydown", "pointerdown", "pointerup"])
    window.addEventListener(type, resume, true);

  const follow_visibility = () => {
    if (document.hidden)
      context.suspend().catch(() => {});
    else
      resume();
  };
  document.addEventListener("visibilitychange", follow_visibility);
  follow_visibility();
  return true;
});

EM_JS(void, audio_close, (void), {
  Module.audioContext.close();
});

EM_JS(bool, audio_is_running, (void), {
  return Module.audioContext.state == "running";
});

// The clock stands still while the context is suspended.
EM_JS(double, audio_current_frame, (void), {
  const context = Module.audioContext;
  return Math.ceil(context.currentTime * context.sampleRate);
});

EM_JS(void, audio_queue, (const uint8_t *samples, int frames, double start), {
  const context = Module.audioContext;
  const buffer = context.createBuffer(1, frames, context.sampleRate);
  const channel = buffer.getChannelData(0);
  for (let i = 0; i < frames; i++)
    channel[i] = (HEAPU8[samples + i] - 128) / 128;

  const source = context.createBufferSource();
  source.buffer = buffer;
  source.connect(context.destination);
  source.start(start / context.sampleRate);
});

static void fill_queue(void *data) {
  (void)data;

  bool running = audio_is_running();
  if (running != web_audio.running) {
    BR_LOG_DEBUG("Audio running: %d", running);
    web_audio.running = running;
  }

  double now = audio_current_frame();
  if (web_audio.next_frame < now + START_DELAY_FRAMES) {
    BR_LOG_DEBUG("Audio queue almost ran empty, restarting it");
    web_audio.next_frame = now + START_DELAY_FRAMES;
  }

  while (web_audio.next_frame < now + QUEUE_FRAMES) {
    uint8_t block[BLOCK_FRAMES];
    br_mixer_mix(&web_audio.mixer, block, BLOCK_FRAMES);
    audio_queue(block, BLOCK_FRAMES, web_audio.next_frame);
    web_audio.next_frame += BLOCK_FRAMES;
  }
}

bool br_audio_init() {
  assert(!web_audio.initialized);

  if (!audio_open(BR_AUDIO_SAMPLE_RATE)) {
    BR_LOG_ERROR("The browser does not support Web Audio");
    return false;
  }

  br_mixer_reset(&web_audio.mixer);
  web_audio.next_frame = START_DELAY_FRAMES;
  web_audio.timer =
      emscripten_set_interval(fill_queue, QUEUE_INTERVAL_MS, NULL);
  web_audio.running = false;
  web_audio.initialized = true;
  BR_LOG_INFO("Initialized audio system, may be silent until a key press or "
              "click");
  return true;
}

void br_audio_shutdown() {
  if (!web_audio.initialized)
    return;

  emscripten_clear_interval(web_audio.timer);
  audio_close();
  web_audio.initialized = false;
  BR_LOG_DEBUG("Audio system shut down");
}

static void start_voice(BrSound *sound, float volume, bool looping) {
  assert(sound && sound->data);
  // br_app_create() fails if audio can't start, so this is a call made
  // before br_audio_init() or after br_audio_shutdown().
  assert(web_audio.initialized);

  if (sound->size == 0) {
    BR_LOG_ERROR("Refusing to play a sound with no samples");
    return;
  }

  // Nothing is mixed while audio is suspended, so sounds would pile up and then
  // all play at once.
  if (!looping && !audio_is_running()) {
    BR_LOG_TRACE("Audio is not running, dropping sound");
    return;
  }

  if (volume < 0.0f)
    volume = 0.0f;

  if (!br_mixer_play(&web_audio.mixer, sound, volume, looping)) {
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
  if (!web_audio.initialized)
    return;
  br_mixer_stop(&web_audio.mixer, sound);
}
