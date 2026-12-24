#include "ds.h"
#include "speaker.h"
#include "audioevent.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define C(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int wmain(int argc,wchar_t **argv){
    unsigned char r[64]={0};r[0]=1;C(!ds_headphones_present(r));r[54]=1;C(ds_headphones_present(r));
    ds_build_speaker_route(r,48,1);C(r[0]==2&&r[1]==0xa0&&r[2]==0x80&&r[6]==0x64&&r[8]==0x7c&&r[38]==2);
    ds_build_effect(r,48,13,21,2,1,1,2,3);unsigned char prev[48];memcpy(prev,r,48);ds_apply_speaker_route(r,48,1);C(r[3]==prev[3]&&r[4]==prev[4]&&!memcmp(r+11,prev+11,22)&&!memcmp(r+44,prev+44,4)&&(r[1]&15)==(prev[1]&15));
    if(argc>1){ C(speaker_load_assets(argv[1])==7);
    for(int cue=1;cue<=7;cue++){SpeakerVoice v={0};C(speaker_asset_valid(cue));speaker_start(&v,cue,65);float max=0;int count=0;while(v.cue&&count<150000){float s=speaker_sample(&v,48000);if(fabsf(s)>max)max=fabsf(s);C(isfinite(s)&&fabsf(s)<=.28f);count++;}
      printf("Original asset cue %d peak %.3f samples %d\n",cue,max,count);C(max>.02f&&max<=.19f&&!v.cue);} }else{puts("No local game audio supplied; optional asset check skipped.");}
    C(audioevent_cue(4044758991u)==SPEAKER_SHIFT_POSSESS);audioevent_note(4044758991u,500);audioevent_note(2727468090u,520);C(audioevent_take(530)==SPEAKER_SHIFT_POSSESS); C(audioevent_cue(295696459u)==SPEAKER_SHIFT_LAYER&&audioevent_cue(2727468090u)==SPEAKER_STOP_LAYER&&audioevent_cue(3158429739u)==SPEAKER_SHIFT_ZOOM&&audioevent_cue(524343117u)==SPEAKER_CHECKPOINT&&audioevent_cue(4284969722u)==SPEAKER_CHECKPOINT&&audioevent_cue(4203375351u)==SPEAKER_MENU_SELECT);
    audioevent_note(524343117u,1000);audioevent_note(4203375351u,1050);C(audioevent_take(1100)==SPEAKER_CHECKPOINT);audioevent_note(3063554414u,1000);C(!audioevent_take(1300));C(!audioevent_install(NULL));
    speaker_unload_assets();SpeakerVoice v={0};speaker_start(&v,2,100);C(!v.cue&&speaker_sample(&v,48000)==0);
    puts("PASS exact event whitelist, optional original asset playback, no generated fallback, speaker/haptics packet isolation");return 0;
}