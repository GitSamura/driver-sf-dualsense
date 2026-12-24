#ifndef DS_H
#define DS_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdint.h>
typedef struct {
    HANDLE handle;
    HANDLE read_event;
    HANDLE write_event;
    OVERLAPPED read_ov;
    unsigned short in_len,out_len;
    unsigned char report[128];
    int pending;
} DsDevice;
int ds_open(DsDevice *d);
void ds_close(DsDevice *d);
int ds_read(DsDevice *d,DWORD timeout,XINPUT_GAMEPAD *state);
int ds_effect(DsDevice *d, unsigned char left, unsigned char right, unsigned char brake, unsigned char gas, unsigned char red, unsigned char green, unsigned char blue);
int ds_effect_mode(DsDevice *d, unsigned char left, unsigned char right, unsigned char brake, unsigned char gas, unsigned char red, unsigned char green, unsigned char blue, int audio);
void ds_reset(DsDevice *d);
void ds_decode(const unsigned char *report,XINPUT_GAMEPAD *state);
void ds_build_effect(unsigned char *report,size_t size,unsigned char left,unsigned char right,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue);
int ds_light_setup(DsDevice *d);
int ds_effect_panel(DsDevice *d,unsigned char left,unsigned char right,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds);
int ds_touch(const unsigned char *report,int *id,int *x,int *y);
int ds_effect_dynamic(DsDevice *d,unsigned char left,unsigned char right,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds,int brake_hz,int gas_hz);
void ds_build_trigger_vibration(unsigned char *out,unsigned zone,unsigned amplitude,unsigned frequency);

int ds_headphones_present(const unsigned char *report);
void ds_build_speaker_route(unsigned char *report,size_t size,int speaker);
int ds_speaker_route(DsDevice *d,int speaker);
void ds_apply_speaker_route(unsigned char *report,size_t size,int speaker);
int ds_effect_dynamic_speaker(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds,int brake_hz,int gas_hz,int speaker);
#endif




