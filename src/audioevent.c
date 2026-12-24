/* Observe successfully posted original Wwise events; original calls unmodified.
   ID names and source mapping verified independently from original bank and native call sites. */
#include "audioevent.h"
#include "speaker.h"
#include <string.h>
static SRWLOCK lock=SRWLOCK_INIT;
static int queued;static DWORD queued_tick;static volatile LONG trace_enabled=0;static AudioEventTrace trace[256];static unsigned trace_at=0,trace_size=0;
typedef uint32_t (__cdecl *PostEvent)(uint32_t,uint32_t,uint32_t,void*,void*,uint32_t,void*);
static PostEvent original;
int audioevent_cue(uint32_t id){
    switch(id){
    case 4044758991u:return SPEAKER_SHIFT_POSSESS; case 3158429739u:return SPEAKER_SHIFT_ZOOM;
    // Secondary original layer is shared by the game's preview, camera fly and ZapOut events.
    case 1944744809u:case 1953819265u:case 295696459u:case 2393439607u:case 3134363795u:case 2927108414u:return SPEAKER_SHIFT_LAYER;
    case 2727468090u:case 2393979914u:return SPEAKER_STOP_LAYER;
    case 524343117u:return SPEAKER_CHECKPOINT;
    case 4284969722u:return SPEAKER_CHECKPOINT;
    case 1927068452u:return SPEAKER_MENU_MOVE;
    case 4203375351u:return SPEAKER_MENU_SELECT;
    case 3063554414u:return SPEAKER_MENU_BACK;
    default:return 0;
    }
}
void audioevent_note(uint32_t event,DWORD tick){
    int cue=audioevent_cue(event);if(!cue||!TryAcquireSRWLockExclusive(&lock))return;
    if(cue==SPEAKER_SHIFT_POSSESS||tick-queued_tick>200||(queued!=SPEAKER_SHIFT_POSSESS&&(queued!=SPEAKER_CHECKPOINT||cue==SPEAKER_CHECKPOINT||cue==SPEAKER_STOP_LAYER))){queued=cue;queued_tick=tick;}
    ReleaseSRWLockExclusive(&lock);
}
int audioevent_take(DWORD now){AcquireSRWLockExclusive(&lock);int cue=now-queued_tick<=200?queued:0;queued=0;ReleaseSRWLockExclusive(&lock);return cue;}
void audioevent_trace(int enabled){InterlockedExchange(&trace_enabled,enabled?1:0);}
static void trace_add(uint32_t id,uint32_t object,DWORD now){
    if(!InterlockedCompareExchange(&trace_enabled,0,0)||!TryAcquireSRWLockExclusive(&lock))return;
    trace[trace_at]=(AudioEventTrace){now,id,object};trace_at=(trace_at+1)%256;if(trace_size<256)trace_size++;ReleaseSRWLockExclusive(&lock);
}
unsigned audioevent_trace_window(AudioEventTrace *out,unsigned capacity,DWORD start,DWORD end){
    unsigned n=0;AcquireSRWLockShared(&lock);unsigned begin=(trace_at+256-trace_size)%256;
    for(unsigned i=0;i<trace_size&&n<capacity;i++){
        AudioEventTrace v=trace[(begin+i)%256];if(v.tick-start<=end-start)out[n++]=v;
    }
    ReleaseSRWLockShared(&lock);return n;
}
static uint32_t __cdecl hook(uint32_t id,uint32_t obj,uint32_t flags,void* callback,void* cookie,uint32_t count,void* sources){
    uint32_t playing=original(id,obj,flags,callback,cookie,count,sources);
    if(playing){DWORD now=GetTickCount();trace_add(id,obj,now);audioevent_note(id,now);}return playing;
}
static void jump(unsigned char* at,const void* to){at[0]=0xe9;uint32_t rel=(uint32_t)((uintptr_t)to-(uintptr_t)(at+5));memcpy(at+1,&rel,4);}
int audioevent_install(void (*log)(const char*)){
    HMODULE exe=GetModuleHandleW(0);
    unsigned char *target=(void*)GetProcAddress(exe,"?PostEvent@SoundEngine@AK@@YAKKIKP6AXW4AkCallbackType@@PAUAkCallbackInfo@@@ZPAXKPAUAkExternalSourceInfo@@@Z");
    static const unsigned char expected[]={0x83,0xec,0x10,0x53,0x57,0x8b,0x7c,0x24,0x30,0x33,0xc0,0x85,0xff,0x74,0x30};
    if(!target||target!=(unsigned char*)exe+0x854da0||memcmp(target,expected,sizeof(expected))){if(log)log("Original sound event observation unavailable: signature mismatch");return 0;}
    unsigned char *trampoline=VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!trampoline)return 0;
    memcpy(trampoline,target,5);jump(trampoline+5,target+5);DWORD old;
    if(!VirtualProtect(trampoline,32,PAGE_EXECUTE_READ,&old)){VirtualFree(trampoline,0,MEM_RELEASE);return 0;}
    FlushInstructionCache(GetCurrentProcess(),trampoline,32);original=(PostEvent)trampoline;
    if(!VirtualProtect(target,5,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(trampoline,0,MEM_RELEASE);original=0;return 0;}
    unsigned char patch[5];patch[0]=0xe9;uint32_t delta=(uint32_t)((uintptr_t)hook-(uintptr_t)(target+5));memcpy(patch+1,&delta,4);
    memcpy(target,patch,5);FlushInstructionCache(GetCurrentProcess(),target,5);DWORD unused;VirtualProtect(target,5,old,&unused);
    if(log)log("Original Wwise sound event observer installed: selected original interface/zoom/layer/possession, optional event trace");return 1;
}