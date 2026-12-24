/* Diagnostic only: reads actual game Wwise RTPC messages, never changes their values.
   Bank v48 STMG IDs and exact Driver.exe native xrefs independently corroborate names.
   No engine effect until association with the player is verified. */
#include "rtpc.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
static SRWLOCK lock=SRWLOCK_INIT;
static RtpcSample samples[RTPC_MAX];
static int field(uint32_t id){
    switch(id){
    case 2622292257u:return RTPC_RPM;   // vehicle_rpm
    case 589616355u:return RTPC_GEAR;   // vehicle_gear
    case 1648086160u:return RTPC_LOAD;  // vehicle_engineload
    case 1501155019u:return RTPC_SPEED; // vehicle_speed
    default:return -1;
    }
}
void rtpc_observe(uint32_t id,float val,uint32_t object,DWORD now){
    int f=field(id);if(f<0||!object||object==UINT32_MAX||!isfinite(val)||fabsf(val)>100000.f)return;
    if(!TryAcquireSRWLockExclusive(&lock))return;
    RtpcSample *dest=0,*oldest=&samples[0];DWORD oldest_age=0;
    for(unsigned i=0;i<RTPC_MAX;i++){
        RtpcSample *v=&samples[i];
        if(v->seen&&v->object==object){dest=v;break;}
        DWORD age=0;
        if(!v->seen)age=UINT32_MAX;
        else{
            DWORD best_age=UINT32_MAX;
            for(int j=0;j<RTPC_FIELDS;j++)if(v->seen&(1u<<j)){DWORD a=now-v->tick[j];if(a<best_age)best_age=a;}
            age=best_age;
        }
        if(age>=oldest_age){oldest_age=age;oldest=v;}
    }
    if(!dest){dest=oldest;memset(dest,0,sizeof(*dest));dest->object=object;}
    dest->seen|=1u<<f;dest->value[f]=val;dest->tick[f]=now;
    ReleaseSRWLockExclusive(&lock);
}
unsigned rtpc_snapshot(RtpcSample *out,unsigned capacity,DWORD now){
    if(!out||!capacity)return 0;unsigned n=0;
    AcquireSRWLockShared(&lock);
    for(unsigned i=0;i<RTPC_MAX&&n<capacity;i++){
        RtpcSample v=samples[i];unsigned fresh=0;
        for(int j=0;j<RTPC_FIELDS;j++)if((v.seen&(1u<<j))&&now-v.tick[j]<=1500)fresh|=1u<<j;
        if(!fresh)continue;v.seen=fresh;out[n++]=v;
    }
    ReleaseSRWLockShared(&lock);return n;
}
typedef int (__cdecl *SetRtpc)(uint32_t,float,uint32_t);
static SetRtpc original;
static int __cdecl hook(uint32_t id,float value,uint32_t object){
    int ret=original(id,value,object);
    if(ret==1)rtpc_observe(id,value,object,GetTickCount());
    return ret;
}
static void jump(unsigned char* at,const void* to){
    at[0]=0xe9;uint32_t rel=(uint32_t)((uintptr_t)to-(uintptr_t)(at+5));memcpy(at+1,&rel,4);
}
int rtpc_install(void (*log)(const char*)){
    HMODULE exe=GetModuleHandleW(0);
    unsigned char *target=(void*)GetProcAddress(exe,"?SetRTPCValue@SoundEngine@AK@@YA?AW4AKRESULT@@KMI@Z");
    static const unsigned char expected[]={0x83,0xec,0x2c,0x8b,0x4c,0x24,0x30,0x8b,0x54,0x24,0x38,0xf3,0x0f,0x10,0x44,0x24};
    if(!target||target!=(unsigned char*)exe+0x8512d0||memcmp(target,expected,sizeof(expected))){
      if(log)log("Wwise RTPC diagnostic unavailable: export signature mismatch");return 0;
    }
    unsigned char* trampoline=VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!trampoline)return 0;memcpy(trampoline,target,7);jump(trampoline+7,target+7);
    DWORD old;
    if(!VirtualProtect(trampoline,32,PAGE_EXECUTE_READ,&old)){VirtualFree(trampoline,0,MEM_RELEASE);return 0;}
    FlushInstructionCache(GetCurrentProcess(),trampoline,32);original=(SetRtpc)trampoline;
    if(!VirtualProtect(target,7,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(trampoline,0,MEM_RELEASE);original=0;return 0;}
    unsigned char patch[7]={0x90,0x90,0x90,0x90,0x90,0x90,0x90};patch[0]=0xe9;
    uint32_t delta=(uint32_t)((uintptr_t)hook-(uintptr_t)(target+5));memcpy(patch+1,&delta,4);
    memcpy(target,patch,7);FlushInstructionCache(GetCurrentProcess(),target,7);
    DWORD unused;VirtualProtect(target,7,old,&unused);
    if(log)log("Wwise RTPC diagnostic installed: real engine RPM/gear/load/speed; observation only");return 1;
}
// The player is the unique fully updated object; traffic lacks gear, duplicate engine emitter lacks speed.
// Independently cross-check Lua speed (same units, verified in runtime logs). Require three distinct
// fresh Lua snapshots and reset immediately on ambiguity, data age, or leaving a car.
static int fresh(const RtpcSample *v,DWORD now){
    if(v->seen!=15||!v->object)return 0;
    for(int k=0;k<RTPC_FIELDS;k++)if(now-v->tick[k]>180||!isfinite(v->value[k]))return 0;
    return v->value[RTPC_RPM]>=0&&v->value[RTPC_RPM]<=15000&&
        v->value[RTPC_GEAR]>=-2&&v->value[RTPC_GEAR]<=16&&
        v->value[RTPC_LOAD]>=-1.1f&&v->value[RTPC_LOAD]<=1.1f;
}
int rtpc_match(RtpcMatch *m,const RtpcSample *samples,unsigned count,DWORD now,DWORD lua_tick,float lua_speed,int driving,RtpcSample *out){
    memset(out,0,sizeof(*out));
    if(!driving||now-lua_tick>180||!isfinite(lua_speed)){memset(m,0,sizeof(*m));return 0;}
    if(lua_tick!=m->lua_tick){
        m->lua_tick=lua_tick;unsigned full=0;const RtpcSample *candidate=0;
        for(unsigned i=0;i<count;i++)if(fresh(&samples[i],now)){full++;candidate=&samples[i];}
        // No guessed speed scales or arbitrary per-object offsets.
        if(full!=1||fabsf(fabsf(candidate->value[RTPC_SPEED])-fabsf(lua_speed))>1.5f){
            m->candidate=0;m->matches=0;memset(&m->selected,0,sizeof(m->selected));return 0;
        }
        if(candidate->object!=m->candidate){m->candidate=candidate->object;m->matches=1;memset(&m->selected,0,sizeof(m->selected));}
        else if(m->matches<3)m->matches++;
        if(m->matches>=3)m->selected=*candidate;
    }
    if(m->matches<3)return 0;
    if(!fresh(&m->selected,now)){m->candidate=0;m->matches=0;memset(&m->selected,0,sizeof(m->selected));return 0;}
    *out=m->selected;return 1;
}