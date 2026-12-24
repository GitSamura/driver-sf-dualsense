/* Single-player, read-only Lua telemetry. Ref: Yeethan69/DriverSF 1.04.1114.
   Locally checked Lua 5.1 ABI and exact function entry signatures. No game disk edits.
   Read only within a protected game Lua call, restore Lua stack, never replace gameplay functions.
   Feature defaults OFF unless explicitly enabled in the project config. */
#include "telemetry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

typedef struct lua_State lua_State;
typedef int (__cdecl *Pcall)(lua_State*,int,int,int);
typedef int (__cdecl *CFunc)(lua_State*);
static Pcall original;
static int (__cdecl *gettop)(lua_State*);
static void (__cdecl *settop)(lua_State*,int);
static void (__cdecl *getfield)(lua_State*,int,const char*);
static int (__cdecl *type)(lua_State*,int);
static int (__cdecl *tobool)(lua_State*,int);
static const char* (__cdecl *tolstring)(lua_State*,int,size_t*);
static void (__cdecl *pushcclosure)(lua_State*,CFunc,int);
static SRWLOCK lock=SRWLOCK_INIT;
static DriverTelemetry latest,working;
static volatile LONG guard=0;
static DWORD last_sample,last_log;
static void (*log_cb)(const char*);
#define GLOBALS (-10002)
#define TBOOLEAN 1
#define TNUMBER 3
#define TTABLE 5
#define TNIL 0

DriverTelemetry telemetry_read(void){
    DriverTelemetry s;
    AcquireSRWLockShared(&lock);s=latest;ReleaseSRWLockShared(&lock);return s;
}
static void pop(lua_State* L){settop(L,-2);}
static int bool_field(lua_State* L,int index,const char* key,int expected){
    getfield(L,index,key);
    int ok=type(L,-1)==TBOOLEAN && tobool(L,-1)==expected;
    pop(L);return ok;
}
static int number_field(lua_State* L,int index,const char* key,float* v){
    getfield(L,index,key);
    int ok=0;
    if(type(L,-1)==TNUMBER){
        const char* s=tolstring(L,-1,0);char* end=0;
        if(s){float n=strtof(s,&end);if(end!=s&&isfinite(n)){*v=n;ok=1;}}
    }
    pop(L);return ok;
}
static int __cdecl sample(lua_State* L){
    getfield(L,GLOBALS,"gameStatus");
    if(type(L,-1)!=TTABLE)return 0;
    // Do not sample online gameplay. Require actual offline status.
    getfield(L,-1,"onlineSession");
    int offline=type(L,-1)==TNIL||(type(L,-1)==TBOOLEAN&&!tobool(L,-1));
    pop(L);int unpaused=bool_field(L,-1,"simulationPaused",0);pop(L);
    if(!offline)return 0;
    getfield(L,GLOBALS,"localPlayer");
    if(type(L,-1)!=TTABLE)return 0;
    working.valid=1;working.paused=!unpaused||!bool_field(L,-1,"inCutscene",0);if(working.paused)return 0;
    working.in_zap=bool_field(L,-1,"inZap",1);
    if(!bool_field(L,-1,"isInControl",1)||!bool_field(L,-1,"inZap",0)
       ||!bool_field(L,-1,"zapTransition",0)||!bool_field(L,-1,"inCutscene",0))return 0;
    if(!number_field(L,-1,"lastCollisionTime",&working.collision_time))working.collision_time=0;
    getfield(L,-1,"currentVehicle");
    if(type(L,-1)!=TTABLE)return 0;
    if(!number_field(L,-1,"SNVID",&working.vehicle_id))working.vehicle_id=0;
    if(!number_field(L,-1,"speed",&working.speed)||!number_field(L,-1,"damage",&working.damage))return 0;
    if(fabsf(working.speed)>500.f||working.damage<0||working.damage>1.1f)return 0;
    working.driving=1;return 0;
}
static int __cdecl hook(lua_State* L,int nargs,int nresults,int err){
    int result=original(L,nargs,nresults,err);
    DWORD now=GetTickCount();
    if(result||now-last_sample<50||InterlockedCompareExchange(&guard,1,0))return result;
    last_sample=now;
    int top=gettop(L);memset(&working,0,sizeof(working));working.tick=now;
    pushcclosure(L,sample,0);
    int sampled=original(L,0,0,0);
    settop(L,top);
    if(sampled)memset(&working,0,sizeof(working));
    DriverTelemetry before=telemetry_read();
    AcquireSRWLockExclusive(&lock);latest=working;ReleaseSRWLockExclusive(&lock);
    if(log_cb&&(before.valid!=working.valid||before.driving!=working.driving||now-last_log>=3000)){
        char msg[196];snprintf(msg,sizeof(msg),"Lua telemetry: valid=%d driving=%d speed=%.2f damage=%.3f lastCollision=%.3f",working.valid,working.driving,working.speed,working.damage,working.collision_time);log_cb(msg);last_log=now;
    }
    InterlockedExchange(&guard,0);return result;
}
typedef struct {DWORD rva; unsigned char bytes[8];} Signature;
static const Signature sigs[]={
 {0x1f1ca0,{0x8b,0x4c,0x24,0x10,0x83,0xec,0x08,0x56}},
 {0x1e9300,{0x8b,0x4c,0x24,0x04,0x8b,0x41,0x08,0x2b}},
 {0x1e9310,{0x8b,0x4c,0x24,0x08,0x8b,0x44,0x24,0x04}},
 {0x1ef640,{0x8b,0x4c,0x24,0x08,0x83,0xec,0x08,0x53}},
 {0x1e9410,{0x8b,0x4c,0x24,0x08,0x8b,0x54,0x24,0x04}},
 {0x1e94e0,{0x8b,0x4c,0x24,0x08,0x8b,0x54,0x24,0x04}},
 {0x1f2d20,{0x56,0x8b,0x74,0x24,0x08,0x57,0x8b,0x7c}},
 {0x201540,{0x53,0x55,0x56,0x8b,0x74,0x24,0x10,0x8b}}
};
static void jump(unsigned char* at,const void* to){
    at[0]=0xe9;uint32_t rel=(uint32_t)((uintptr_t)to-(uintptr_t)(at+5));memcpy(at+1,&rel,4);
}
int telemetry_install(void (*log)(const char*)){
    log_cb=log;
    unsigned char* base=(unsigned char*)GetModuleHandleW(0);
    if(!base)return 0;
    IMAGE_DOS_HEADER* dos=(IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0||dos->e_lfanew>4096)return 0;
    IMAGE_NT_HEADERS32* pe=(IMAGE_NT_HEADERS32*)(base+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE||pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386)return 0;
    for(unsigned i=0;i<sizeof(sigs)/sizeof(sigs[0]);i++){
        if(sigs[i].rva+8>=pe->OptionalHeader.SizeOfImage||memcmp(base+sigs[i].rva,sigs[i].bytes,8)){
            if(log)log("Lua telemetry disabled: executable signature mismatch");return 0;
        }
    }
    gettop=(void*)(base+0x1e9300);settop=(void*)(base+0x1e9310);
    getfield=(void*)(base+0x1ef640);type=(void*)(base+0x1e9410);
    tobool=(void*)(base+0x1e94e0);tolstring=(void*)(base+0x1f2d20);
    pushcclosure=(void*)(base+0x201540);
    unsigned char* target=base+0x1f1ca0;
    unsigned char* trampoline=VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!trampoline)return 0;
    // First two complete instructions: mov ecx,[esp+10h]; sub esp,8. No relative operands.
    memcpy(trampoline,target,7);jump(trampoline+7,target+7);
    DWORD old;
    if(!VirtualProtect(trampoline,32,PAGE_EXECUTE_READ,&old)){VirtualFree(trampoline,0,MEM_RELEASE);return 0;}
    FlushInstructionCache(GetCurrentProcess(),trampoline,32);
    original=(Pcall)trampoline;
    if(!VirtualProtect(target,7,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(trampoline,0,MEM_RELEASE);original=0;return 0;}
    unsigned char patch[7]={0x90,0x90,0x90,0x90,0x90,0x90,0x90};
    patch[0]=0xe9;uint32_t delta=(uint32_t)((uintptr_t)hook-(uintptr_t)(target+5));memcpy(patch+1,&delta,4);
    memcpy(target,patch,7);FlushInstructionCache(GetCurrentProcess(),target,7);
    DWORD unused;VirtualProtect(target,7,old,&unused);
    if(log)log("Read-only Lua telemetry diagnostic installed (8 exact signatures)");
    return 1;
}