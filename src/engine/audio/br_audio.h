#ifndef BR_AUDIO_H
#define BR_AUDIO_H

#include "borka_audio.h"
#include "borka_console.h"
#include <stdbool.h>

#define BR_AUDIO_VOLUME_MIN 0
#define BR_AUDIO_VOLUME_MAX 100

bool br_audio_init();
void br_audio_shutdown();
// Scales everything that plays, on top of the volume each sound is played at.
// In percent, and back at BR_AUDIO_VOLUME_MAX after every br_audio_init().
void br_audio_set_volume(int volume);
int br_audio_get_volume(void);
// Adds the "volume" command to the console.
bool br_audio_register_command(BrConsole *console);
BrSound *br_sound_create(const char *filepath);

#endif // BR_AUDIO_H
