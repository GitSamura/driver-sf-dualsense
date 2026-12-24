#ifndef DS_AUDIO_H
#define DS_AUDIO_H
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include "speaker.h"
typedef struct {
    IAudioClient *client;
    IAudioRenderClient *render;
    UINT32 frames;
    unsigned rate, format;
    int com_ready;
    int started;
    double phase_left,phase_right,phase_engine,phase_impact;
    float amp_left,amp_right,amp_engine,amp_impact,frequency_engine;SpeakerVoice voice;
} DsAudio;
int da_open(DsAudio *a);
int da_pump(DsAudio *a,float low,float high);
int da_pump_mix(DsAudio *a,float low,float high,float engine,float engine_hz,float impact);
void da_close(DsAudio *a);
#endif


