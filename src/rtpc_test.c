#include "rtpc.h"
#include <stdio.h>
#define C(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
    RtpcSample s[RTPC_MAX];rtpc_observe(2622292257u,5000,44,100);rtpc_observe(589616355u,3,44,100);rtpc_observe(1648086160u,.75f,44,101);rtpc_observe(1501155019u,41.5f,44,102);
    rtpc_observe(2622292257u,2000,12,100);rtpc_observe(111,123,88,100);rtpc_observe(2622292257u,2000,0xffffffff,100);
    unsigned n=rtpc_snapshot(s,RTPC_MAX,103);C(n==2);int matched=0;for(unsigned i=0;i<n;i++)if(s[i].object==44){C(s[i].seen==15&&s[i].value[0]==5000&&s[i].value[1]==3);matched=1;}C(matched);
    C(rtpc_snapshot(s,RTPC_MAX,1800)==0);C(!rtpc_install(NULL));
RtpcMatch m={0};RtpcSample full[2]={0},v={0};full[0].object=44;full[0].seen=15;full[0].value[0]=5000;full[0].value[1]=3;full[0].value[2]=.75f;full[0].value[3]=30;
for(unsigned i=0;i<3;i++){unsigned ms=2000+i*50;for(int f=0;f<4;f++)full[0].tick[f]=ms;int ok=rtpc_match(&m,full,1,ms,ms,30,1,&v);C(ok==(i==2));C(rtpc_match(&m,0,0,ms+4,ms,30,1,&v)==(i==2));}
C(v.object==44);
full[1]=full[0];full[1].object=55;for(int f=0;f<4;f++)full[0].tick[f]=full[1].tick[f]=2150;
C(!rtpc_match(&m,full,2,2150,2150,30,1,&v));C(!rtpc_match(&m,full,1,2150,2150,30,0,&v));puts("RTPC observation filter, per-object isolation, stale reset, foreign exe refusal PASS");return 0;
}