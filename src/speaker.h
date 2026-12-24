#ifndef DRIVER_SPEAKER_H
#define DRIVER_SPEAKER_H
#include <stdint.h>
#include <wchar.h>
enum { SPEAKER_NONE=0,SPEAKER_MENU_MOVE=1,SPEAKER_CHECKPOINT=2,SPEAKER_MENU_SELECT=3,SPEAKER_MENU_BACK=4,SPEAKER_SHIFT_ZOOM=5,SPEAKER_SHIFT_LAYER=6,SPEAKER_SHIFT_POSSESS=7,SPEAKER_STOP_LAYER=8 };
typedef struct {int cue;double position;float gain;} SpeakerVoice;
int speaker_load_assets(const wchar_t *directory);
void speaker_unload_assets(void);
int speaker_asset_valid(int cue);
void speaker_start(SpeakerVoice *s,int cue,int percent);
void speaker_cancel(SpeakerVoice *s);
float speaker_sample(SpeakerVoice *s,unsigned rate);
#endif