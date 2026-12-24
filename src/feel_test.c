#include "feel.h"
#include "ds.h"
#include <stdio.h>
#include <math.h>
int main(void){
    TouchFilter t;feel_touch_reset(&t);int x,y;feel_touch(&t,1,100,100,.004f,1200,&x,&y);
    if(x||y)return 1;
    int prev=0;
    for(int i=1;i<=16;i++){feel_touch(&t,1,100+i*3,100,.004f,1200,&x,&y);if(x<prev||x>28000||y!=0)return 2;prev=x;}
    printf("Touch steady swipe filtered output=%d\n",x);
    if(x<3000||x>=28000)return 3;
    int start=x;
    for(int i=0;i<20;i++)feel_touch(&t,1,148,100,.004f,1200,&x,&y);
    if(x>=start)return 4;
    feel_touch(&t,-1,0,0,.004f,1200,&x,&y);if(x||y)return 5;
    FeelState s={0};FeelOut o;
    feel_step(&s,.004f,1,0,0,0,0,100,100,100,2,2,1,&o);
    if(o.engine!=0||o.impact!=0||o.gas_hz!=0)return 6;
    for(int i=0;i<240;i++)feel_step(&s,.004f,1,.9f,0,.03f,.02f,100,100,100,2,2,1,&o);
    printf("Throttle load engine amplitude=%f freq=%f trigger pulse=%d\n",o.engine,o.engine_hz,o.gas_hz);
    if(o.engine<.12f||o.gas_hz<20||o.gas>2)return 7;
    feel_step(&s,.004f,1,.9f,.8f,.8f,.6f,100,100,100,2,2,1,&o);
    float hit=o.impact;if(hit<.15f||hit>.35f)return 8;
    for(int i=0;i<75;i++)feel_step(&s,.004f,1,.9f,.8f,0,0,100,100,100,2,2,1,&o);
    if(o.impact>=hit*.2f)return 9;
    feel_step(&s,.004f,0,1,1,1,1,100,100,100,2,2,1,&o);
    if(o.low||o.high||o.engine||o.impact||o.brake||o.gas||o.gas_hz||o.brake_hz)return 10;
    unsigned char effect[11];ds_build_trigger_vibration(effect,3,2,42);
    if(effect[0]!=0x26||effect[9]!=42||effect[1]!=0xf8||effect[2]!=3)return 11;
    ds_build_trigger_vibration(effect,3,0,42);if(effect[0]!=0x05)return 12;
    puts("Smoothed touch, engine load, real-rumble transient, bounded trigger vibration and inactive reset PASS");
    return 0;
}

