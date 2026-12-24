/* Original implementation using Windows HID API; report protocol references in docs/REFERENCES.md. */
#include "ds.h"
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

int ds_open(DsDevice *d) {
    memset(d,0,sizeof(*d)); d->handle=INVALID_HANDLE_VALUE;
    GUID guid; HidD_GetHidGuid(&guid);
    HDEVINFO devices=SetupDiGetClassDevsW(&guid,0,0,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
    if(devices==INVALID_HANDLE_VALUE)return 0;
    for(DWORD i=0;;i++){
        SP_DEVICE_INTERFACE_DATA iface={0};iface.cbSize=sizeof(iface);
        if(!SetupDiEnumDeviceInterfaces(devices,0,&guid,i,&iface))break;
        DWORD bytes=0;SetupDiGetDeviceInterfaceDetailW(devices,&iface,0,0,&bytes,0);
        if(bytes<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)||bytes>65536)continue;
        SP_DEVICE_INTERFACE_DETAIL_DATA_W *detail=calloc(1,bytes);if(!detail)break;
        detail->cbSize=sizeof(*detail);
        if(!SetupDiGetDeviceInterfaceDetailW(devices,&iface,detail,bytes,0,0)){free(detail);continue;}
        // Sony USB controller interface. No Bluetooth or other HID devices.
        if(!wcsstr(detail->DevicePath,L"vid_054c&pid_0ce6")&&!wcsstr(detail->DevicePath,L"VID_054C&PID_0CE6")){free(detail);continue;}
        if(!wcsstr(detail->DevicePath,L"mi_03")&&!wcsstr(detail->DevicePath,L"MI_03")){free(detail);continue;}
        HANDLE handle=CreateFileW(detail->DevicePath,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,0);free(detail);
        if(handle==INVALID_HANDLE_VALUE)continue;
        HIDD_ATTRIBUTES attr={0};attr.Size=sizeof(attr);
        PHIDP_PREPARSED_DATA prep=0; HIDP_CAPS caps={0};
        int ok=HidD_GetAttributes(handle,&attr)&&attr.VendorID==0x054c&&attr.ProductID==0x0ce6&&HidD_GetPreparsedData(handle,&prep);
        if(ok)ok=HidP_GetCaps(prep,&caps)==HIDP_STATUS_SUCCESS;
        if(prep)HidD_FreePreparsedData(prep);
        if(!ok||caps.UsagePage!=1||caps.Usage!=5||caps.InputReportByteLength!=64||caps.OutputReportByteLength<48||caps.OutputReportByteLength>64){CloseHandle(handle);continue;}
        d->handle=handle;d->in_len=caps.InputReportByteLength;d->out_len=caps.OutputReportByteLength;
        HidD_SetNumInputBuffers(handle,8);
        d->read_event=CreateEventW(0,TRUE,FALSE,0);d->write_event=CreateEventW(0,TRUE,FALSE,0);
        if(!d->read_event||!d->write_event){ds_close(d);break;}
        d->read_ov.hEvent=d->read_event;break;
    }
    SetupDiDestroyDeviceInfoList(devices);
    return d->handle!=INVALID_HANDLE_VALUE;
}
void ds_close(DsDevice *d){
    if(d->handle!=INVALID_HANDLE_VALUE){CancelIoEx(d->handle,0);if(d->pending){DWORD n;GetOverlappedResult(d->handle,&d->read_ov,&n,TRUE);}CloseHandle(d->handle);}
    if(d->read_event)CloseHandle(d->read_event);
    if(d->write_event)CloseHandle(d->write_event);
    d->handle=INVALID_HANDLE_VALUE;d->read_event=d->write_event=0;d->pending=0;
}
static short axis(unsigned x,int invert){
    int v=(int)x-128;
    int val=v<0?v*256:v*32767/127;
    if(v>=-2&&v<=2)val=0;
    if(invert)val=val==-32768?32767:-val;
    return (short)val;
}
void ds_decode(const unsigned char *r,XINPUT_GAMEPAD *s){
    memset(s,0,sizeof(*s));s->sThumbLX=axis(r[1],0);s->sThumbLY=axis(r[2],1);s->sThumbRX=axis(r[3],0);s->sThumbRY=axis(r[4],1);
    s->bLeftTrigger=r[5];s->bRightTrigger=r[6];
    static const WORD hats[9]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT|XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_UP,0};
    unsigned int h=r[8]&15; if(h<9)s->wButtons=hats[h];
    if(r[8]&0x10)s->wButtons|=XINPUT_GAMEPAD_X;
    if(r[8]&0x20)s->wButtons|=XINPUT_GAMEPAD_A;
    if(r[8]&0x40)s->wButtons|=XINPUT_GAMEPAD_B;
    if(r[8]&0x80)s->wButtons|=XINPUT_GAMEPAD_Y;
    if(r[9]&1)s->wButtons|=XINPUT_GAMEPAD_LEFT_SHOULDER;
    if(r[9]&2)s->wButtons|=XINPUT_GAMEPAD_RIGHT_SHOULDER;
    if((r[9]&0x10)||(r[10]&2))s->wButtons|=XINPUT_GAMEPAD_BACK;
    if(r[9]&0x20)s->wButtons|=XINPUT_GAMEPAD_START;
    if(r[9]&0x40)s->wButtons|=XINPUT_GAMEPAD_LEFT_THUMB;
    if(r[9]&0x80)s->wButtons|=XINPUT_GAMEPAD_RIGHT_THUMB;
}
int ds_read(DsDevice *d,DWORD timeout,XINPUT_GAMEPAD *state){
    if(d->handle==INVALID_HANDLE_VALUE)return -1;
    DWORD n=0;
    if(!d->pending){
        ResetEvent(d->read_event);
        if(ReadFile(d->handle,d->report,d->in_len,&n,&d->read_ov)){
            if(n!=64||d->report[0]!=1)return 0;
            ds_decode(d->report,state);return 1;
        }
        if(GetLastError()!=ERROR_IO_PENDING)return -1;
        d->pending=1;
    }
    DWORD wait=WaitForSingleObject(d->read_event,timeout);
    if(wait==WAIT_TIMEOUT)return 0;
    if(wait!=WAIT_OBJECT_0)return -1;
    d->pending=0;if(!GetOverlappedResult(d->handle,&d->read_ov,&n,FALSE))return -1;
    if(n!=64||d->report[0]!=1)return 0;
    ds_decode(d->report,state);return 1;
}
// Progressive resistance profile: leave initial travel free, then gently increase per zone.
// This is stable while focused; no sudden engagement on a physical threshold.
static void resistance(unsigned char *out,unsigned zone,unsigned maximum){
    memset(out,0,11);out[0]=0x05;
    if(maximum==0||zone>9)return;
    if(maximum>3)maximum=3;
    uint16_t active=0;uint32_t force=0;
    for(unsigned i=zone;i<10;i++){
        unsigned strength=1+(maximum-1)*(i-zone)/(9-zone?9-zone:1);
        active|=(uint16_t)(1u<<i);force|=(uint32_t)(strength-1)<<(3*i);
    }
    out[0]=0x21;out[1]=(unsigned char)active;out[2]=(unsigned char)(active>>8);
    for(unsigned i=0;i<4;i++)out[3+i]=(unsigned char)(force>>(i*8));
}
int ds_touch(const unsigned char *r,int *id,int *x,int *y){
    // Full 64-byte USB input: source contact 1 at payload byte32, second at payload36.
    if(r[0]!=1||(r[33]&0x80)==0x80||!(r[37]&0x80))return 0;
    unsigned px=r[34]|((r[35]&15u)<<8),py=(r[35]>>4)|(r[36]<<4);
    if(px>=1920||py>=1080)return 0;
    *id=r[33]&0x7f;*x=(int)px;*y=(int)py;return 1;
}
void ds_build_effect(unsigned char *r,size_t size,unsigned char left,unsigned char right,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue){
    if(size<48)return;memset(r,0,size);
    r[0]=2; r[1]=0x0f; // compatible dual-motor rumble + trigger-valid flags
    r[2]=0x14; // lightbar color and player indicator
    r[3]=right>127?127:right;r[4]=left>127?127:left;
    resistance(r+11,3,gas); resistance(r+22,2,brake);
    r[44]=0x24;r[45]=red;r[46]=green;r[47]=blue;
}
static int ds_write(DsDevice *d,const unsigned char *report){
    if(d->handle==INVALID_HANDLE_VALUE)return 0;
    OVERLAPPED ov={0};ov.hEvent=d->write_event;ResetEvent(d->write_event);DWORD n=0;
    if(WriteFile(d->handle,report,d->out_len,&n,&ov))return n==d->out_len;
    if(GetLastError()!=ERROR_IO_PENDING)return 0;
    if(WaitForSingleObject(d->write_event,50)!=WAIT_OBJECT_0){CancelIoEx(d->handle,&ov);GetOverlappedResult(d->handle,&ov,&n,TRUE);return 0;}
    return GetOverlappedResult(d->handle,&ov,&n,FALSE)&&n==d->out_len;
}
int ds_light_setup(DsDevice *d){
    if(d->handle==INVALID_HANDLE_VALUE)return 0;
    unsigned char report[128]={0};
    // Sony/LINUX hid-playstation reset_leds: explicit setup valid bit, fade-out animation.
    report[0]=2;report[39]=2;report[42]=2;
    return ds_write(d,report);
}
// Verified 0x26 trigger-vibration format: active 10 zones, packed 3-bit amplitudes, frequency byte 9.
void ds_build_trigger_vibration(unsigned char *out,unsigned zone,unsigned amplitude,unsigned frequency){
    memset(out,0,11);out[0]=0x05;if(zone>9||amplitude==0||frequency==0)return;
    if(amplitude>2)amplitude=2;if(frequency>45)frequency=45;
    uint16_t active=0;uint32_t strength=0;
    for(unsigned i=zone;i<10;i++){active|=(uint16_t)(1u<<i);strength|=(uint32_t)(amplitude-1)<<(3*i);}
    out[0]=0x26;out[1]=(unsigned char)active;out[2]=(unsigned char)(active>>8);
    for(int i=0;i<4;i++)out[3+i]=(unsigned char)(strength>>(i*8));out[9]=(unsigned char)frequency;
}
int ds_effect_dynamic_speaker(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds,int brake_hz,int gas_hz,int speaker){
    if(d->handle==INVALID_HANDLE_VALUE)return 0;
    unsigned char report[128];ds_build_effect(report,d->out_len,l,r,brake,gas,red,green,blue);
    if(audio){report[1]=0x0c;report[3]=report[4]=0;} if(gas_hz>0)ds_build_trigger_vibration(report+11,3,gas,gas_hz);if(brake_hz>0)ds_build_trigger_vibration(report+22,3,brake,brake_hz);
    if(leds){report[44]=(panel&0x1f)|0x20;}else{report[2]&=~0x14;}
    if(speaker)ds_apply_speaker_route(report,d->out_len,1);
    return ds_write(d,report);
}
int ds_effect_dynamic(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds,int brake_hz,int gas_hz){return ds_effect_dynamic_speaker(d,l,r,brake,gas,red,green,blue,audio,panel,leds,brake_hz,gas_hz,0);}
int ds_effect_panel(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio,unsigned char panel,int leds){return ds_effect_dynamic(d,l,r,brake,gas,red,green,blue,audio,panel,leds,0,0);}
int ds_effect_mode(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue,int audio){return ds_effect_panel(d,l,r,brake,gas,red,green,blue,audio,4,1);}
int ds_effect(DsDevice *d,unsigned char l,unsigned char r,unsigned char brake,unsigned char gas,unsigned char red,unsigned char green,unsigned char blue){return ds_effect_mode(d,l,r,brake,gas,red,green,blue,0);}
void ds_reset(DsDevice *d){if(d->handle!=INVALID_HANDLE_VALUE)ds_effect(d,0,0,0,0,0,0,25);}



// Linux hid-playstation: USB report status[1] = offset 54, bit 0 headphone detection.
// Separate audio flags; do not alter motor, trigger, microphone, system audio or LEDs.
int ds_headphones_present(const unsigned char *r){return r&&r[0]==1&&(r[54]&1)?1:0;}
void ds_apply_speaker_route(unsigned char *r,size_t size,int speaker){
    if(size<48)return;
    r[1]|=0x80; // AudioControl enable (does not include microphone volume)
    if(speaker){
        r[1]|=0x20; // speaker volume enable
        r[6]=0x64; // hardware speaker level, software cue remains bounded
        r[8]=0x7c; // Windows USB confirmed speaker-only path
        r[2]|=0x80;
        r[38]=2; // Linux verified +6dB preamp, no changes to mic/headphones
    }else{
        r[8]=0x4c; // Windows headphone path; do not force headphone volume.
    }
}
void ds_build_speaker_route(unsigned char *r,size_t size,int speaker){
    if(size<48)return;memset(r,0,size);r[0]=2;ds_apply_speaker_route(r,size,speaker);
}
int ds_speaker_route(DsDevice *d,int speaker){
    if(d->handle==INVALID_HANDLE_VALUE)return 0;
    unsigned char report[128];ds_build_speaker_route(report,d->out_len,speaker);return ds_write(d,report);
}