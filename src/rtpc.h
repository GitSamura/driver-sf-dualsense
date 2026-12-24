#ifndef DRIVER_RTPC_H
#define DRIVER_RTPC_H
#include <windows.h>
#include <stdint.h>
enum { RTPC_RPM=0,RTPC_GEAR=1,RTPC_LOAD=2,RTPC_SPEED=3,RTPC_FIELDS=4,RTPC_MAX=96 };
typedef struct {uint32_t object,tick[RTPC_FIELDS];float value[RTPC_FIELDS];unsigned seen;} RtpcSample;
void rtpc_observe(uint32_t id,float value,uint32_t object,DWORD now);
unsigned rtpc_snapshot(RtpcSample *out,unsigned capacity,DWORD now);
int rtpc_install(void (*log)(const char*));
typedef struct {uint32_t candidate,lua_tick;unsigned matches;RtpcSample selected;} RtpcMatch;
int rtpc_match(RtpcMatch *m,const RtpcSample *samples,unsigned count,DWORD now,DWORD lua_tick,float lua_speed,int driving,RtpcSample *out);
#endif