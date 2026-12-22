#ifndef BORKA_AUDIO_H
#define BORKA_AUDIO_H

#include <stdint.h>

/**
 * Audio format the engine plays back. Sounds are handed to the backend
 * as-is, so every loaded file has to already match these.
 */
#define BR_AUDIO_SAMPLE_RATE 22050
#define BR_AUDIO_CHANNELS 1
#define BR_AUDIO_BITS_PER_SAMPLE 8

/**
 * @brief Represents a sound.
 */
typedef struct {
  uint8_t *data; /**< Audio sample data. */
  uint32_t size; /**< Size of the audio data. */
} BrSound;

/**
 * @brief Creates a BrSound instance from an audio file.
 *
 * @param filepath Path to the audio file. Must not be NULL.
 * @return The newly created BrSound instance, or NULL if the file can't be
 * read or decoded.
 *
 * @note Which file formats are recognised depends on the AUDIO_FORMATS
 *       build option (wav, flac).
 * @note Audio must match BR_AUDIO_SAMPLE_RATE, BR_AUDIO_CHANNELS and
 *       BR_AUDIO_BITS_PER_SAMPLE.
 * @note Should be destroyed with br_sound_destroy() when no longer needed.
 */
BrSound *br_sound_create(const char *filepath);

/**
 * @brief Destroys the sound instance and frees its memory.
 *
 * @param sound Sound instance to destroy. Passing NULL is safe and does
 * nothing.
 */
void br_sound_destroy(BrSound *sound);

/**
 * @brief Starts playing a sound.
 *
 * Returns right away. The sound is heard about a tenth of a second later, or
 * not at all if too many sounds are already playing.
 *
 * @note On the web, nothing is heard until the player has pressed a key or
 * clicked. Sounds started before then are dropped, except looping ones.
 * Playback pauses while the page is hidden.
 *
 * @param sound Sound to play. Must not be NULL.
 */
void br_sound_play(BrSound *sound);

/**
 * @brief Starts playing a sound at a given volume.
 *
 * Otherwise the same as br_sound_play().
 *
 * @param sound Sound to play. Must not be NULL.
 * @param volume Scales the sound: 0.0 is silent and 1.0 leaves it as
 *               authored. Values above 1.0 amplify quiet assets, which is
 *               only safe while the mix stays in range; the mixer clamps
 *               anything louder than full scale.
 */
void br_sound_play_at_volume(BrSound *sound, float volume);

/**
 * @brief Starts playing a sound on repeat.
 *
 * Suits anything that should run continuously, such as background music or
 * an ambience bed. Returns right away. The sound keeps looping until
 * br_sound_stop() is called, it is destroyed, or the audio system shuts down,
 * so it has to stay alive for as long as it should be heard.
 *
 * @param sound Sound to loop. Must not be NULL.
 * @param volume Scales the sound, as for br_sound_play_at_volume().
 */
void br_sound_play_looping(BrSound *sound, float volume);

/**
 * @brief Stops every voice currently playing the given sound.
 *
 * Mainly for looping sounds, which otherwise play until they are destroyed.
 * Stopping a sound that is not playing does nothing.
 *
 * @param sound Sound to stop.
 */
void br_sound_stop(BrSound *sound);

#endif // BORKA_AUDIO_H
