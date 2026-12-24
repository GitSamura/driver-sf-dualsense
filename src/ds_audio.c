#define INITGUID
/* Synthetic low/high XInput-rumble waveforms to DualSense USB haptic channels only.
   Shared WASAPI, no system/default endpoint changes; only exactly verified 4ch Sony endpoint. */
#include "ds_audio.h"
#include <functiondiscoverykeys_devpkey.h>
#include <ksmedia.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
static void quiet_release(DsAudio *a){
    if(a->client&&a->started){IAudioClient_Stop(a->client);IAudioClient_Reset(a->client);}
    if(a->render)IAudioRenderClient_Release(a->render);
    if(a->client)IAudioClient_Release(a->client);
    a->render=NULL;a->client=NULL;a->started=0;
}
void da_close(DsAudio *a){quiet_release(a);if(a->com_ready)CoUninitialize();memset(a,0,sizeof(*a));}
int da_open(DsAudio *a){
    memset(a,0,sizeof(*a));HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);if(FAILED(hr))return 0;a->com_ready=1;
    IMMDeviceEnumerator *e=NULL;IMMDeviceCollection *c=NULL;IMMDevice *candidate=NULL;
    hr=CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_INPROC_SERVER,&IID_IMMDeviceEnumerator,(void**)&e);if(FAILED(hr))goto fail;
    hr=IMMDeviceEnumerator_EnumAudioEndpoints(e,eRender,DEVICE_STATE_ACTIVE,&c);if(FAILED(hr))goto fail;
    UINT count=0;if(FAILED(IMMDeviceCollection_GetCount(c,&count)))goto fail;
    for(UINT i=0;i<count;i++){
        IMMDevice *d=NULL;IPropertyStore *p=NULL;PROPVARIANT name;PropVariantInit(&name);
        if(FAILED(IMMDeviceCollection_Item(c,i,&d)))continue;
        int match=SUCCEEDED(IMMDevice_OpenPropertyStore(d,STGM_READ,&p))&&SUCCEEDED(IPropertyStore_GetValue(p,&PKEY_Device_FriendlyName,&name))&&name.vt==VT_LPWSTR&&name.pwszVal&&wcsstr(name.pwszVal,L"DualSense Wireless Controller");
        PropVariantClear(&name);if(p)IPropertyStore_Release(p);
        if(match){if(candidate){IMMDevice_Release(d);goto fail;}candidate=d;}else IMMDevice_Release(d);
    }
    if(!candidate)goto fail;
    hr=IMMDevice_Activate(candidate,&IID_IAudioClient,CLSCTX_INPROC_SERVER,NULL,(void**)&a->client);if(FAILED(hr))goto fail;
    WAVEFORMATEX *mix=NULL;hr=IAudioClient_GetMixFormat(a->client,&mix);if(FAILED(hr)||!mix)goto fail;
    // Endpoint must explicitly map channels 3/4 to rear pair. Reject stereo, unusual masks or formats.
    int valid=0;
    if(mix->nChannels==4&&mix->nSamplesPerSec==48000&&mix->wFormatTag==WAVE_FORMAT_EXTENSIBLE&&mix->cbSize>=22){
        WAVEFORMATEXTENSIBLE *x=(WAVEFORMATEXTENSIBLE*)mix;
        if(x->dwChannelMask==0x33){
            if(x->SubFormat.Data1==1&&mix->wBitsPerSample==16&&mix->nBlockAlign==8){a->format=16;valid=1;}
            if(x->SubFormat.Data1==3&&mix->wBitsPerSample==32&&mix->nBlockAlign==16){a->format=32;valid=1;}
        }
    }
    if(!valid){CoTaskMemFree(mix);goto fail;}
    a->rate=mix->nSamplesPerSec;
    hr=IAudioClient_Initialize(a->client,AUDCLNT_SHAREMODE_SHARED,0,300000,0,mix,NULL);CoTaskMemFree(mix);if(FAILED(hr))goto fail;
    if(FAILED(IAudioClient_GetBufferSize(a->client,&a->frames))||a->frames==0||a->frames>8192)goto fail;
    if(FAILED(IAudioClient_GetService(a->client,&IID_IAudioRenderClient,(void**)&a->render)))goto fail;
    IMMDevice_Release(candidate);IMMDeviceCollection_Release(c);IMMDeviceEnumerator_Release(e);return 1;
fail:
    if(candidate)IMMDevice_Release(candidate);if(c)IMMDeviceCollection_Release(c);if(e)IMMDeviceEnumerator_Release(e);
    da_close(a);return 0;
}
int da_pump_mix(DsAudio *a,float low,float high,float engine,float engine_hz,float impact){
    if(!a->client||!a->render)return 0;
    if(low<0)low=0;if(high<0)high=0;if(low>0.38f)low=0.38f;if(high>0.38f)high=0.38f; if(engine<0)engine=0;if(engine>0.24f)engine=0.24f;if(impact<0)impact=0;if(impact>0.35f)impact=0.35f;if(engine_hz<30)engine_hz=30;if(engine_hz>110)engine_hz=110;
    if(!a->started){
        if(low==0&&high==0&&engine==0&&impact==0&&!a->voice.cue)return 1;
        BYTE *silence=NULL;UINT32 frames=a->frames;
        if(FAILED(IAudioRenderClient_GetBuffer(a->render,frames,&silence)))return 0;
        if(FAILED(IAudioRenderClient_ReleaseBuffer(a->render,frames,AUDCLNT_BUFFERFLAGS_SILENT)))return 0;
        if(FAILED(IAudioClient_Start(a->client)))return 0;a->started=1;
    }
    UINT32 padding=0;if(FAILED(IAudioClient_GetCurrentPadding(a->client,&padding))||padding>a->frames)return 0;
    UINT32 n=a->frames-padding;if(n==0)return 1;
    BYTE *data=NULL;if(FAILED(IAudioRenderClient_GetBuffer(a->render,n,&data)))return 0;
    const double two_pi=6.283185307179586, step_l=two_pi*55.0/a->rate,step_r=two_pi*115.0/a->rate;
    for(UINT32 i=0;i<n;i++){
        a->amp_left+=(low-a->amp_left)*0.004f;a->amp_right+=(high-a->amp_right)*0.004f;
        a->amp_engine+=(engine-a->amp_engine)*0.001f;a->amp_impact+=(impact-a->amp_impact)*0.006f; a->frequency_engine+=(engine_hz-a->frequency_engine)*0.0004f;
        float engine_wave=a->amp_engine*(0.78f*(float)sin(a->phase_engine)+0.22f*(float)sin(2*a->phase_engine));float hit=a->amp_impact*(float)sin(a->phase_impact);
        float l=a->amp_left*(float)sin(a->phase_left)+engine_wave+hit,r=a->amp_right*(float)sin(a->phase_right)+0.85f*engine_wave+0.9f*hit;
        if(l>0.55f)l=0.55f;if(l<-.55f)l=-.55f;if(r>.55f)r=.55f;if(r<-.55f)r=-.55f; a->phase_engine+=two_pi*a->frequency_engine/a->rate;if(a->phase_engine>two_pi)a->phase_engine-=two_pi; a->phase_impact+=two_pi*80/a->rate;if(a->phase_impact>two_pi)a->phase_impact-=two_pi;
        a->phase_left+=step_l;if(a->phase_left>two_pi)a->phase_left-=two_pi;
        a->phase_right+=step_r;if(a->phase_right>two_pi)a->phase_right-=two_pi;
        float cue=speaker_sample(&a->voice,a->rate);
        if(a->format==16){int16_t *f=(int16_t*)data+4*i;f[0]=f[1]=(int16_t)(cue*32767);f[2]=(int16_t)(l*32767);f[3]=(int16_t)(r*32767);}
        else{float *f=(float*)data+4*i;f[0]=f[1]=cue;f[2]=l;f[3]=r;}
    }
    return SUCCEEDED(IAudioRenderClient_ReleaseBuffer(a->render,n,0));
}



int da_pump(DsAudio *a,float low,float high){return da_pump_mix(a,low,high,0,35,0);}
