#include "feel.h"
#include <stdio.h>
#include <math.h>
#define CHECK(x) do { if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;} }while(0)
int main(void){
    VehicleFeelState s={0}; FeelOut o={0}; unsigned tick=100;
    vehicle_feel_step(&s,.05f,1,tick,0,0,0,7,1,0,0,0,45,55,2,2,&o);
    CHECK(o.gas==0&&o.engine==0&&o.impact==0);
    for(int i=1;i<=20;i++){
        tick+=50;vehicle_feel_step(&s,.05f,1,tick,i*.35f,0,0,7,1,0,0,0,45,55,2,2,&o);
    }
    CHECK(o.gas==2&&o.engine==0&&o.gas_hz==0);
    for(int i=1;i<=10;i++){
        tick+=50;vehicle_feel_step(&s,.05f,1,tick,7-i*.4f,0,0,7,0,1,0,0,45,55,2,2,&o);
    }
    CHECK(o.gas==0&&o.brake==2&&o.brake_hz==0);
    tick+=50;vehicle_feel_step(&s,.05f,1,tick,1,.20f,16.675f,7,0,1,.3f,.6f,45,55,2,2,&o);
    printf("confirmed collision amplitude %.3f stock low %.3f high %.3f\n",o.impact,o.low,o.high);
    CHECK(o.impact>.04f&&o.impact<=.11f&&o.low>0&&o.high>0);
    for(int i=0;i<20;i++){tick+=50;vehicle_feel_step(&s,.05f,1,tick,1,.20f,16.675f,7,0,0,0,0,45,55,2,2,&o);}
    CHECK(o.impact<.001f);
    tick+=50; vehicle_feel_step(&s,.05f,1,tick,50,.7f,25,8,1,0,0,0,45,55,2,2,&o);
    CHECK(o.impact==0&&o.gas==1);
    vehicle_feel_step(&s,.05f,0,tick,50,.7f,25,8,1,1,1,1,45,55,2,2,&o);
    CHECK(o.gas==0&&o.brake==0&&o.low==0&&o.high==0&&o.impact==0);
    puts("PASS actual acceleration/deceleration, collision edge, no repeat impact, vehicle swap, Shift/pause/stale reset, no engine/ABS emulation");
    return 0;
}