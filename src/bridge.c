/* Driver San Francisco USB DualSense bridge. Existing XInput 1.3 ABI in game, direct native HID I/O.
   No virtual devices, no memory offsets, no game executable modification. */
#include "ds.h"
#include "ds_audio.h"
#include "feel.h"
#include "telemetry.h"
#include "rtpc.h"
#include "audioevent.h"
#include "mod_paths.h"
#include "compatibility.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

typedef DWORD (WINAPI *GetStateFn)(DWORD,XINPUT_STATE*);
typedef DWORD (WINAPI *SetStateFn)(DWORD,XINPUT_VIBRATION*);
typedef DWORD (WINAPI *GetCapsFn)(DWORD,DWORD,XINPUT_CAPABILITIES*);
static GetStateFn real_get;
static SetStateFn real_set;
static GetCapsFn real_caps;
static HMODULE real_module;
static INIT_ONCE init_once=INIT_ONCE_STATIC_INIT;
static SRWLOCK state_lock=SRWLOCK_INIT;
static DsDevice dev;
static XINPUT_STATE current;
static XINPUT_VIBRATION vibration;
static volatile LONG connected=0,stopping=0,enabled=1;
static DWORD call_tick=0,rumble_tick=0;
static HANDLE stop_event=0;
static int trigger_mode=1,gas_force=1,brake_force=2,rumble_percent=75,lightbar=1,audio_haptics=0,touch_camera=1,touch_sensitivity=1600,engine_percent=100,impact_percent=100,trigger_pulse=1;
static int telemetry_enabled=0,telemetry_ready=0,rtpc_enabled=0,rtpc_ready=0,speaker_enabled=0,speaker_percent=45,speaker_observer_ready=0,shift_trace_enabled=0;
static wchar_t base[MAX_PATH]; static int verbose_log=0;
static void event_log(const char *msg){
    // Startup/device state only by default; gameplay diagnostics opt-in. 
    if(!verbose_log&&(!strncmp(msg,"Lua telemetry:",sizeof("Lua telemetry:")-1)||!strncmp(msg,"Player engine RTPC VERIFIED",sizeof("Player engine RTPC VERIFIED")-1)||!strncmp(msg,"Controller speaker original game cue:",sizeof("Controller speaker original game cue:")-1)))return;
    wchar_t file[MAX_PATH];if(!mod_path(file,MAX_PATH,base,L"\\logs\\bridge.log"))return;
    HANDLE h=CreateFileW(file,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(h==INVALID_HANDLE_VALUE)return;
    SYSTEMTIME t;GetLocalTime(&t);char line[512];int n=snprintf(line,sizeof(line),"%02u:%02u:%02u %s\r\n",t.wHour,t.wMinute,t.wSecond,msg);
    if(n>0&&n<(int)sizeof(line)){DWORD out;WriteFile(h,line,(DWORD)n,&out,0);}
    CloseHandle(h);
}
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static void get_config(){
    wchar_t file[MAX_PATH];if(!mod_path(file,MAX_PATH,base,L"\\DriverDualSense.ini"))return;
    verbose_log=clamp(GetPrivateProfileIntW(L"DualSense",L"VerboseLogging",0,file),0,1);
    shift_trace_enabled=clamp(GetPrivateProfileIntW(L"DualSense",L"ShiftTrace",0,file),0,1);
    speaker_enabled=clamp(GetPrivateProfileIntW(L"DualSense",L"SpeakerEffects",0,file),0,1);
    speaker_percent=clamp(GetPrivateProfileIntW(L"DualSense",L"SpeakerPercent",45,file),0,100);
    rtpc_enabled=clamp(GetPrivateProfileIntW(L"DualSense",L"RTPCDiagnostic",0,file),0,1);
    telemetry_enabled=clamp(GetPrivateProfileIntW(L"DualSense",L"Telemetry",0,file),0,1);
    trigger_mode=clamp(GetPrivateProfileIntW(L"DualSense",L"AdaptiveTriggers",1,file),0,1);
    brake_force=clamp(GetPrivateProfileIntW(L"DualSense",L"BrakeStrength",2,file),0,3);
    gas_force=clamp(GetPrivateProfileIntW(L"DualSense",L"GasStrength",1,file),0,3);
    rumble_percent=clamp(GetPrivateProfileIntW(L"DualSense",L"RumblePercent",75,file),0,100);
    lightbar=clamp(GetPrivateProfileIntW(L"DualSense",L"Lightbar",1,file),0,1);
    audio_haptics=clamp(GetPrivateProfileIntW(L"DualSense",L"AudioHaptics",0,file),0,1);
    touch_camera=clamp(GetPrivateProfileIntW(L"DualSense",L"TouchpadCamera",1,file),0,1);touch_sensitivity=clamp(GetPrivateProfileIntW(L"DualSense",L"TouchpadSensitivity",1600,file),400,3000);
engine_percent=clamp(GetPrivateProfileIntW(L"DualSense",L"EnginePercent",100,file),0,100);impact_percent=clamp(GetPrivateProfileIntW(L"DualSense",L"ImpactPercent",100,file),0,100);trigger_pulse=clamp(GetPrivateProfileIntW(L"DualSense",L"DynamicTriggerPulse",1,file),0,1);
    if(!GetPrivateProfileIntW(L"DualSense",L"RumbleEnabled",1,file))rumble_percent=0;
    if(!GetPrivateProfileIntW(L"DualSense",L"EngineEnabled",1,file))engine_percent=0;
    if(!GetPrivateProfileIntW(L"DualSense",L"ImpactEnabled",1,file))impact_percent=0;
    if(!GetPrivateProfileIntW(L"DualSense",L"AllEffectsEnabled",1,file)){
        speaker_enabled=trigger_mode=trigger_pulse=rumble_percent=engine_percent=impact_percent=audio_haptics=touch_camera=lightbar=0;
    }
}
static void open_settings(void){
    wchar_t exe[MAX_PATH];if(!mod_path(exe,MAX_PATH,base,L"\\DualSenseSettings.exe"))return;
    if(GetFileAttributesW(exe)==INVALID_FILE_ATTRIBUTES){event_log("Settings executable missing");return;}
    STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);
    if(CreateProcessW(exe,NULL,NULL,NULL,FALSE,0,NULL,base,&si,&pi)){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);event_log("DualSense settings opened by Ctrl+F10");}
    else event_log("DualSense settings launch failed");
}
static void publish(const XINPUT_GAMEPAD *s){
    AcquireSRWLockExclusive(&state_lock);
    if(memcmp(&current.Gamepad,s,sizeof(*s))!=0){current.Gamepad=*s;current.dwPacketNumber++;}
    ReleaseSRWLockExclusive(&state_lock);
}
static int foreground(){
    HWND hwnd=GetForegroundWindow();DWORD pid=0;if(!hwnd)return 0;GetWindowThreadProcessId(hwnd,&pid);
    return pid==GetCurrentProcessId();
}
static TouchFilter touch_filter={0};
static DWORD last_touch_tick=0;
static void apply_touch(XINPUT_GAMEPAD *state,const unsigned char *report){
    int id,x,y,rx=0,ry=0;DWORD now=GetTickCount();
    float dt=last_touch_tick?(now-last_touch_tick)/1000.f:.004f;last_touch_tick=now;
    if(!touch_camera||(report[10]&2)||!ds_touch(report,&id,&x,&y)){feel_touch_reset(&touch_filter);return;}
    if(abs(state->sThumbRX)>=5000||abs(state->sThumbRY)>=5000){feel_touch_reset(&touch_filter);return;}
    feel_touch(&touch_filter,id,x,y,dt,touch_sensitivity,&rx,&ry);
    state->sThumbRX=(SHORT)rx;state->sThumbRY=(SHORT)ry;
}
static DWORD WINAPI run_worker(void *arg){
    (void)arg;
    DWORD last_scan=GetTickCount()-2000,last_input=GetTickCount(),last_effect=0,last_hot=0,last_rtpc=0,last_lua=0,last_route=0,trace_mark=0;
    unsigned char last[10];memset(last,255,sizeof(last)); FeelState feel={0};VehicleFeelState vehicle_feel={0};EngineFeelState engine_feel={0};RtpcMatch match={0};RtpcSample player_rtpc={0};unsigned last_player_obj=0;DWORD feel_tick=GetTickCount();int last_active_logged=-1;int was_active=0,write_errors=0; DsAudio audio={0};int use_audio=0;int jack=-1,speaker_ready=0,trace_state=0,trace_pending=0,settings_key=0,audio_attempted=0;
    while(!InterlockedCompareExchange(&stopping,0,0)){
        DWORD now=GetTickCount();
        int key=foreground()&&(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState(VK_F10)&0x8000);
        if(key&&!settings_key)open_settings();settings_key=key;
        if(dev.handle==INVALID_HANDLE_VALUE){
            if(now-last_scan>=1500){
                last_scan=now;
                if(ds_open(&dev)){event_log("Sony DualSense USB interface opened");if(lightbar)event_log(ds_light_setup(&dev)?"Sony lightbar initialization sent":"Sony lightbar initialization failed");last_input=now;memset(last,255,sizeof(last));write_errors=0;}
            }
            if(dev.handle==INVALID_HANDLE_VALUE){WaitForSingleObject(stop_event,50);continue;}
        }
        XINPUT_GAMEPAD fresh={0};
        const int rd=ds_read(&dev,8,&fresh);
        if(rd>0){
            if(!InterlockedExchange(&connected,1))event_log("DualSense input report verified; game slot 0 available");
            int new_jack=ds_headphones_present(dev.report);
            apply_touch(&fresh,dev.report);publish(&fresh);last_input=GetTickCount(); if((audio_haptics||speaker_enabled)&&!use_audio&&!audio_attempted){audio_attempted=1;use_audio=da_open(&audio);if(use_audio){event_log("Four-channel Sony audio haptics initialized");memset(last,255,sizeof(last));} else {audio_haptics=0;event_log("Four-channel haptics not available; compatible physical rumble retained");}}
            if(speaker_enabled&&use_audio&&new_jack!=jack){
                int was_speaker=speaker_ready;jack=new_jack;speaker_ready=0;
                if(jack){if(was_speaker)ds_speaker_route(&dev,0);speaker_cancel(&audio.voice);event_log("Controller speaker muted: headphone jack inserted");}
                else{speaker_ready=ds_speaker_route(&dev,1);event_log(speaker_ready?"Controller speaker route initialized (separate front channels)":"Controller speaker route unavailable; haptics unchanged");}
            }
        }
        now=GetTickCount();
        if(rd<0||now-last_input>1000){
            InterlockedExchange(&connected,0);da_close(&audio);use_audio=0;ds_reset(&dev);ds_close(&dev);event_log("DualSense disconnected or no HID input, system XInput fallback");last_scan=now;audio_attempted=0;was_active=0;feel_touch_reset(&touch_filter);memset(&feel,0,sizeof(feel));memset(&vehicle_feel,0,sizeof(vehicle_feel));memset(&engine_feel,0,sizeof(engine_feel));memset(&match,0,sizeof(match));last_lua=0;last_player_obj=0;jack=-1;speaker_ready=0;continue;
        }
        XINPUT_GAMEPAD gp;XINPUT_VIBRATION v;DWORD called,rumble_at;
        AcquireSRWLockShared(&state_lock);gp=current.Gamepad;v=vibration;called=call_tick;rumble_at=rumble_tick;ReleaseSRWLockShared(&state_lock);
        // Only give any physical feedback in the game's foreground with recent controller use.
        int active=InterlockedCompareExchange(&enabled,0,0)&&foreground()&&now-called<750&&InterlockedCompareExchange(&connected,0,0);
        unsigned char effect[10]={0}; // low & high rumble, L2, R2, RGB, panel, L2/R2 Hz
        float gl=0,gh=0;
        if(active&&now-rumble_at<1500){gl=v.wLeftMotorSpeed/65535.f;gh=v.wRightMotorSpeed/65535.f;}
        DriverTelemetry t=telemetry_read();
        int driving=active&&telemetry_ready&&t.valid&&t.driving&&now-t.tick<=250;
        int engine_valid=0;
        if(rtpc_ready){
            if(!driving||!t.tick||now-t.tick>180){memset(&match,0,sizeof(match));last_lua=0;}
            else if(t.tick!=last_lua){
                last_lua=t.tick;RtpcSample candidates[RTPC_MAX];unsigned n=rtpc_snapshot(candidates,RTPC_MAX,now);
                rtpc_match(&match,candidates,n,now,t.tick,t.speed,driving,&player_rtpc);
            }
            engine_valid=rtpc_match(&match,0,0,now,t.tick,t.speed,driving,&player_rtpc);
        }
        unsigned player_obj=engine_valid?player_rtpc.object:0;
        if(player_obj!=last_player_obj||(engine_valid&&now-last_rtpc>=3000)){
            char msg[256];if(engine_valid){
                snprintf(msg,sizeof(msg),"Player engine RTPC VERIFIED obj=%u RPM=%.1f gear=%.0f load=%.3f speed=%.2f LuaSpeed=%.2f",
                    player_obj,player_rtpc.value[0],player_rtpc.value[1],player_rtpc.value[2],player_rtpc.value[3],t.speed);
                event_log(msg);last_rtpc=now;
            }else if(last_player_obj)event_log("Player engine RTPC unavailable: neutral engine/trigger effects");
            last_player_obj=player_obj;
        }
        FeelOut mix;
        if(telemetry_ready){
            vehicle_feel_step(&vehicle_feel,(now-feel_tick)/1000.f,driving,t.tick,t.speed,t.damage,t.collision_time,t.vehicle_id,gp.bRightTrigger/255.f,gp.bLeftTrigger/255.f,gl,gh,rumble_percent,impact_percent,trigger_mode?gas_force:0,trigger_mode?brake_force:0,&mix);
        }else{
            // Without verified telemetry, only stock game rumble: no fabricated driving effects.
            feel_step(&feel,(now-feel_tick)/1000.f,active,0,0,gl,gh,rumble_percent,0,0,0,0,0,&mix);
        }
        if(telemetry_ready){
            // Preserve real collision/stock rumble; replace old resistance-only response with verified engine.
            if(rtpc_ready){
                engine_feel_step(&engine_feel,(now-feel_tick)/1000.f,engine_valid,player_obj,
                    player_rtpc.value[0],player_rtpc.value[2],player_rtpc.value[1],t.speed,vehicle_feel.accel,
                    gp.bRightTrigger/255.f,gp.bLeftTrigger/255.f,engine_percent,trigger_mode,trigger_pulse,&mix);
                if(!engine_valid){mix.gas=0;mix.brake=0;mix.gas_hz=mix.brake_hz=0;}
            }else{mix.gas=0;mix.brake=0;mix.gas_hz=mix.brake_hz=0;}
        }
        if(!gas_force){mix.gas=0;mix.gas_hz=0;}if(!brake_force){mix.brake=0;mix.brake_hz=0;} feel_tick=now;
        if(active){
            effect[0]=(unsigned char)clamp((int)((mix.low+mix.engine+mix.impact)*230),0,127);
            effect[1]=(unsigned char)clamp((int)((mix.high+mix.engine+mix.impact)*230),0,127);
            effect[2]=(unsigned char)mix.brake;effect[3]=(unsigned char)mix.gas;
            effect[8]=(unsigned char)mix.brake_hz;effect[9]=(unsigned char)mix.gas_hz;
            // Distinct colors and five player indicator LEDs follow physical pedals.
            if(lightbar){
                effect[6]=145; effect[7]=4;
                if(driving&&gp.bRightTrigger>20){effect[5]=(unsigned char)(60+gp.bRightTrigger*160/255);effect[6]=(unsigned char)(110-gp.bRightTrigger*80/255);effect[7]=(gp.bRightTrigger>180)?31:(gp.bRightTrigger>85)?14:4;}
                if(driving&&gp.bLeftTrigger>20){effect[4]=(unsigned char)(90+gp.bLeftTrigger*150/255);effect[5]=12;effect[6]=15;effect[7]=(gp.bLeftTrigger>170)?31:14;}
            }
            if(mix.impact>0.08f){last_hot=now;}
            if(lightbar&&driving&&now-last_hot<180){effect[4]=245;effect[5]=20;effect[6]=10;effect[7]=31;}
        }else if(lightbar){effect[6]=25;effect[7]=4;}
        if(active!=was_active){was_active=active;memset(last,255,sizeof(last));} if(last_active_logged!=active){last_active_logged=active;event_log(active?"Game foreground feedback active: touchpad and configured haptics":"Feedback inactive; triggers off");}
        if(speaker_observer_ready&&shift_trace_enabled){
            int trace_active=active&&t.valid&&now-t.tick<=200&&!t.paused;
            audioevent_trace(trace_active);
            if(!trace_active){trace_state=0;trace_pending=0;}
            else{
                int state=driving?1:t.in_zap?2:0;
                if(state&&trace_state&&state!=trace_state){
                    trace_mark=now;trace_pending=1;
                    char msg[128];snprintf(msg,sizeof(msg),"ShiftTrace transition %d->%d tick=%lu",trace_state,state,(unsigned long)trace_mark);event_log(msg);
                }
                if(state)trace_state=state;
                if(trace_pending&&now-trace_mark>=850){
                    trace_pending=0;AudioEventTrace list[128];unsigned n=audioevent_trace_window(list,128,trace_mark-600,trace_mark+850);
                    char msg[160];snprintf(msg,sizeof(msg),"ShiftTrace window tick=%lu events=%u",(unsigned long)trace_mark,n);event_log(msg);
                    for(unsigned i=0;i<n;i++){snprintf(msg,sizeof(msg),"ShiftTrace relative=%ld event=%u object=%u",(long)(list[i].tick-trace_mark),list[i].id,list[i].object);event_log(msg);}
                }
            }
        }
        int original_cue=speaker_observer_ready?audioevent_take(now):0;
        if(use_audio&&speaker_enabled&&speaker_ready&&!jack&&speaker_observer_ready){
            int valid=t.valid&&now-t.tick<=200;
            if(!active||!valid){speaker_cancel(&audio.voice);}
            else{
                int checkpoint_cue=original_cue==SPEAKER_CHECKPOINT||original_cue==SPEAKER_SHIFT_POSSESS; if(original_cue==SPEAKER_STOP_LAYER&&audio.voice.cue==SPEAKER_SHIFT_LAYER)speaker_cancel(&audio.voice);
                if(t.paused&&audio.voice.cue==SPEAKER_CHECKPOINT)speaker_cancel(&audio.voice);
                if(original_cue&&(!checkpoint_cue||!t.paused)&&speaker_asset_valid(original_cue)){
                    speaker_start(&audio.voice,original_cue,speaker_percent);
                    static const char *names[]={"none","Menu_Move","HUD_Play_Checkpoint/Waypoint","Menu_Select","Menu_Back","ZAP_ZoomDownEmptyCity_OneShot","original shared camera/preview layer","original possession cue (684921399)"};
                    char msg[128];snprintf(msg,sizeof(msg),"Controller speaker original game cue: %s",names[original_cue]);event_log(msg);
                }
            }
        }else speaker_cancel(&audio.voice);
        if(use_audio&&!da_pump_mix(&audio,audio_haptics?mix.low:0,audio_haptics?mix.high:0,audio_haptics?mix.engine:0,mix.engine_hz,audio_haptics?mix.impact:0)){da_close(&audio);use_audio=0;audio_haptics=0;memset(last,255,sizeof(last));event_log("Audio haptics stream failed; physical compatible rumble fallback");}
        int reassert_speaker=speaker_enabled&&speaker_ready&&!jack&&use_audio&&active&&(audio.voice.cue||now-last_route>=250);
        if((now-last_effect>=33&&(memcmp(last,effect,sizeof(last))||reassert_speaker))||now-last_effect>=1000){
            int ok=ds_effect_dynamic_speaker(&dev,effect[0],effect[1],effect[2],effect[3],effect[4],effect[5],effect[6],use_audio&&audio_haptics,effect[7],lightbar,effect[8],effect[9],speaker_ready&&!jack&&use_audio&&active);last_effect=now;if(speaker_ready&&!jack&&use_audio&&active)last_route=now;
            if(ok){memcpy(last,effect,sizeof(last));write_errors=0;}
            else if(++write_errors==1)event_log("HID output write failed; verify USB and other controller tools");
            if(write_errors>=4){InterlockedExchange(&connected,0);da_close(&audio);use_audio=0;ds_reset(&dev);ds_close(&dev);last_scan=now;audio_attempted=0;jack=-1;speaker_ready=0;event_log("Repeated HID write failures: paused device, using system XInput");}
        }
        if(rd==0)WaitForSingleObject(stop_event,2);
    }
    da_close(&audio);speaker_unload_assets();ds_reset(&dev);ds_close(&dev);return 0;
}
static BOOL CALLBACK initialize(PINIT_ONCE once,PVOID param,PVOID *context){
    (void)once;(void)param;(void)context;
    wchar_t dll[MAX_PATH];UINT n=GetSystemDirectoryW(dll,MAX_PATH);
    if(n>0&&n<MAX_PATH-20){wcscat(dll,L"\\xinput1_3.dll");real_module=LoadLibraryW(dll);}
    if(real_module){real_get=(GetStateFn)GetProcAddress(real_module,"XInputGetState");real_set=(SetStateFn)GetProcAddress(real_module,"XInputSetState");real_caps=(GetCapsFn)GetProcAddress(real_module,"XInputGetCapabilities");}
    if(!mod_runtime_dir(base,MAX_PATH))return TRUE; get_config();if(telemetry_enabled){if(driver_host_verified())telemetry_ready=telemetry_install(event_log);else event_log("Unverified game core: controller compatibility mode (native telemetry disabled)");}if(telemetry_ready&&rtpc_enabled)rtpc_ready=rtpc_install(event_log);if(telemetry_ready&&speaker_enabled){wchar_t assets[MAX_PATH];int loaded=mod_path(assets,MAX_PATH,base,L"\\assets\\original-audio")?speaker_load_assets(assets):0;if(loaded==7)speaker_observer_ready=audioevent_install(event_log);else{speaker_enabled=0;event_log("Original sound files missing or invalid; speaker disabled without synthesized fallback");}}if(!speaker_observer_ready)speaker_enabled=0;memset(&dev,0,sizeof(dev));dev.handle=INVALID_HANDLE_VALUE;
    XINPUT_GAMEPAD first={0};
    if(ds_open(&dev)){
        event_log("Sony DualSense USB interface opened at initialization");if(lightbar)event_log(ds_light_setup(&dev)?"Sony lightbar initialization sent":"Sony lightbar initialization failed");
        if(ds_read(&dev,30,&first)>0){publish(&first);InterlockedExchange(&connected,1);event_log("Initial physical DualSense state OK");}
    }else event_log("No USB DualSense initially; fallback active");
    stop_event=CreateEventW(0,TRUE,FALSE,0);
    if(stop_event){HANDLE t=CreateThread(0,0,run_worker,0,0,0);if(t)CloseHandle(t);else{ds_reset(&dev);ds_close(&dev);connected=0;event_log("Worker creation failed, fallback only");}}
    return TRUE;
}
static void ensure(){InitOnceExecuteOnce(&init_once,initialize,0,0);}
static int physical(DWORD i){return i==0&&InterlockedCompareExchange(&connected,0,0);}
BOOL WINAPI proxy_physical_ready(void){ensure();return physical(0)?TRUE:FALSE;}
DWORD WINAPI proxy_get_state(DWORD i,XINPUT_STATE *state){
    if(!state)return ERROR_BAD_ARGUMENTS;ensure();
    if(physical(i)){
        static LONG logged_get=0;if(!InterlockedExchange(&logged_get,1))event_log("Game requested direct Sony input in XInput slot 0");AcquireSRWLockExclusive(&state_lock);call_tick=GetTickCount();*state=current;ReleaseSRWLockExclusive(&state_lock);
        if(!InterlockedCompareExchange(&enabled,0,0)||!foreground())memset(&state->Gamepad,0,sizeof(state->Gamepad));
        return ERROR_SUCCESS;
    }
    return real_get?real_get(i,state):ERROR_DEVICE_NOT_CONNECTED;
}
DWORD WINAPI proxy_set_state(DWORD i,XINPUT_VIBRATION *v){
    if(!v)return ERROR_BAD_ARGUMENTS;ensure();
    if(physical(i)){static LONG rumble_logged=0;if((v->wLeftMotorSpeed||v->wRightMotorSpeed)&&!InterlockedExchange(&rumble_logged,1))event_log("Game sent nonzero vibration command to native DualSense");AcquireSRWLockExclusive(&state_lock);vibration=*v;rumble_tick=GetTickCount();ReleaseSRWLockExclusive(&state_lock);return ERROR_SUCCESS;}
    return real_set?real_set(i,v):ERROR_DEVICE_NOT_CONNECTED;
}
DWORD WINAPI proxy_get_caps(DWORD i,DWORD flags,XINPUT_CAPABILITIES *caps){
    if(!caps)return ERROR_BAD_ARGUMENTS;ensure();
    if(physical(i)){
        if(flags!=0&&flags!=XINPUT_FLAG_GAMEPAD)return ERROR_BAD_ARGUMENTS;
        memset(caps,0,sizeof(*caps));caps->Type=XINPUT_DEVTYPE_GAMEPAD;caps->SubType=XINPUT_DEVSUBTYPE_GAMEPAD;caps->Flags=XINPUT_CAPS_FFB_SUPPORTED;
        caps->Gamepad.wButtons=0xf3ff;caps->Gamepad.bLeftTrigger=caps->Gamepad.bRightTrigger=255;
        caps->Gamepad.sThumbLX=caps->Gamepad.sThumbLY=caps->Gamepad.sThumbRX=caps->Gamepad.sThumbRY=32767;
        caps->Vibration.wLeftMotorSpeed=caps->Vibration.wRightMotorSpeed=65535;return ERROR_SUCCESS;
    }
    return real_caps?real_caps(i,flags,caps):ERROR_DEVICE_NOT_CONNECTED;
}
void WINAPI proxy_enable(BOOL value){ensure();InterlockedExchange(&enabled,value?1:0);if(real_module){typedef void (WINAPI *Fn)(BOOL);Fn f=(Fn)GetProcAddress(real_module,"XInputEnable");if(f)f(value);}}
DWORD WINAPI proxy_battery(DWORD i,BYTE t,XINPUT_BATTERY_INFORMATION *b){
    ensure();if(!b)return ERROR_BAD_ARGUMENTS;if(physical(i)){b->BatteryType=BATTERY_TYPE_WIRED;b->BatteryLevel=BATTERY_LEVEL_FULL;return ERROR_SUCCESS;}
    typedef DWORD (WINAPI *Fn)(DWORD,BYTE,XINPUT_BATTERY_INFORMATION*);Fn f=real_module?(Fn)GetProcAddress(real_module,"XInputGetBatteryInformation"):0;return f?f(i,t,b):ERROR_DEVICE_NOT_CONNECTED;
}
DWORD WINAPI proxy_audio(DWORD i,GUID *render,GUID *capture){
    ensure();if(physical(i)){if(render)memset(render,0,sizeof(*render));if(capture)memset(capture,0,sizeof(*capture));return ERROR_SUCCESS;}
    typedef DWORD (WINAPI *Fn)(DWORD,GUID*,GUID*);Fn f=real_module?(Fn)GetProcAddress(real_module,"XInputGetDSoundAudioDeviceGuids"):0;return f?f(i,render,capture):ERROR_DEVICE_NOT_CONNECTED;
}
DWORD WINAPI proxy_keystroke(DWORD i,DWORD flags,PXINPUT_KEYSTROKE k){
    ensure();if(physical(i))return ERROR_EMPTY;
    typedef DWORD (WINAPI *Fn)(DWORD,DWORD,PXINPUT_KEYSTROKE);Fn f=real_module?(Fn)GetProcAddress(real_module,"XInputGetKeystroke"):0;return f?f(i,flags,k):ERROR_DEVICE_NOT_CONNECTED;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,LPVOID reserved){
    (void)reserved;if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(dll);
    if(reason==DLL_PROCESS_DETACH){InterlockedExchange(&stopping,1);if(stop_event)SetEvent(stop_event);}
    return TRUE;
}





