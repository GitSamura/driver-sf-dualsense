#ifndef DRIVER_AUDIOEVENT_H
#define DRIVER_AUDIOEVENT_H
#include <windows.h>
#include <stdint.h>
int audioevent_install(void (*log)(const char*));
int audioevent_cue(uint32_t event);
void audioevent_note(uint32_t event,DWORD tick);
int audioevent_take(DWORD now);
typedef struct {DWORD tick;uint32_t id,object;} AudioEventTrace;
void audioevent_trace(int enabled);
unsigned audioevent_trace_window(AudioEventTrace *out,unsigned capacity,DWORD start,DWORD end);
#endif