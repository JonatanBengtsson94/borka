#include "../../br_audio.h"

// TODO: Implement this
bool br_audio_init(){return false;}
void br_audio_shutdown(){}
void br_audio_set_volume(int volume){(void)volume;}
int br_audio_get_volume(void){return BR_AUDIO_VOLUME_MAX;}
void br_sound_stop(BrSound *sound){(void)sound;}
