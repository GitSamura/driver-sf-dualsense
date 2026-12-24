/* Playback of exact decoded game assets from the local Wwise bank.
   No synthesized cues and no fallback substitute. Stereo -> mono, resample to endpoint,
   bounded gain and short endpoint fade only. */
#include "speaker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct {unsigned char *memory;const unsigned char *samples;unsigned frames,rate,channels;} Clip;
static Clip clips[8];
static const wchar_t* names[]={0,L"488147044.wav",L"1161792.wav",L"95827178.wav",L"859184777.wav",L"568675483.wav",L"1008126052.wav",L"684921399.wav"};
static unsigned u16(const unsigned char *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static unsigned u32(const unsigned char *p){return u16(p)|(u16(p+2)<<16);}
static float clip(float x,float l,float h){return x<l?l:x>h?h:x;}
void speaker_unload_assets(void){for(int i=1;i<=7;i++){free(clips[i].memory);memset(&clips[i],0,sizeof(clips[i]));}}
static int load_one(Clip *clip,const wchar_t *path){
    FILE *f=_wfopen(path,L"rb");if(!f)return 0;
    if(fseek(f,0,SEEK_END)){fclose(f);return 0;}long len=ftell(f);
    if(len<44||len>1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return 0;}
    unsigned char *d=malloc((size_t)len);if(!d){fclose(f);return 0;}
    size_t read=fread(d,1,(size_t)len,f);fclose(f);
    if(read!=(size_t)len||memcmp(d,"RIFF",4)||memcmp(d+8,"WAVE",4)||u32(d+4)+8u>(unsigned)len){free(d);return 0;}
    unsigned rate=0,frames=0,channels=0,bytes=0;const unsigned char *samples=0;int valid=0;
    for(unsigned pos=12;pos+8u<=(unsigned)len;){
        unsigned n=u32(d+pos+4);if(n>(unsigned)len-pos-8u)break;
        const unsigned char *q=d+pos+8;
        if(!memcmp(d+pos,"fmt ",4)&&n>=16){
            rate=u32(q+4);channels=u16(q+2);valid=(u16(q)==1&&(channels==1||channels==2)&&u16(q+12)==2*channels&&u16(q+14)==16&&(rate>=22050&&rate<=48000));
        }else if(!memcmp(d+pos,"data",4)&&n%2==0){samples=q;bytes=n;}
        pos+=8+n+(n&1);
    }
    if(channels)frames=bytes/(2*channels);if(!valid||!samples||!frames||frames>150000u){free(d);return 0;}
    clip->memory=d;clip->samples=samples;clip->frames=frames;clip->rate=rate;clip->channels=channels;return 1;
}
int speaker_load_assets(const wchar_t *directory){
    speaker_unload_assets();int n=0;
    for(int i=1;i<=7;i++){wchar_t path[512];int chars=swprintf(path,512,L"%ls\\%ls",directory,names[i]);
        if(chars>0&&chars<512&&load_one(&clips[i],path))n++;
    }
    return n;
}
int speaker_asset_valid(int cue){return cue>=1&&cue<=7&&clips[cue].memory!=0;}
void speaker_cancel(SpeakerVoice *s){memset(s,0,sizeof(*s));}
static int is_priority(int c){return c==SPEAKER_CHECKPOINT||c==SPEAKER_SHIFT_ZOOM||c==SPEAKER_SHIFT_POSSESS;}
void speaker_start(SpeakerVoice *s,int cue,int percent){
    if(!speaker_asset_valid(cue)||percent<=0)return;
    if(s->cue==SPEAKER_SHIFT_POSSESS&&cue!=SPEAKER_SHIFT_POSSESS)return; if(is_priority(s->cue)&&!is_priority(cue))return;
    s->cue=cue;s->position=0;s->gain=clip(percent/100.f,0,1)*.28f;
}
static float mono(const Clip *c,unsigned frame){const unsigned char *p=c->samples+2*c->channels*frame;return c->channels==1?(int16_t)u16(p)/32768.f:((int16_t)u16(p)+(int16_t)u16(p+2))/65536.f;}
float speaker_sample(SpeakerVoice *s,unsigned rate){
    if(!speaker_asset_valid(s->cue)||!rate)return 0;
    const Clip *c=&clips[s->cue];unsigned i=(unsigned)s->position;
    if(i>=c->frames){speaker_cancel(s);return 0;}
    unsigned j=i+1<c->frames?i+1:i;float f=(float)(s->position-i);
    float v=mono(c,i)+(mono(c,j)-mono(c,i))*f;
    // 5ms fade only to avoid click on start/stop, otherwise use exact decoded samples.
    float fade=fminf(clip((float)s->position/(.005f*c->rate),0,1),clip((float)(c->frames-s->position)/(.005f*c->rate),0,1));
    s->position+=(double)c->rate/rate;
    return clip(v*s->gain*fade,-.28f,.28f);
}