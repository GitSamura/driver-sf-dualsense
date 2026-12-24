#include "feel.h"
#include <stdio.h>
#include <math.h>
#define C(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
    EngineFeelState s={0};FeelOut o={0};
    for(int i=0;i<20;i++)engine_feel_step(&s,.025f,1,44,900,0,1,0,0,0,0,65,1,1,&o);
    C(o.engine>0&&o.engine<.03f&&o.gas==0);
    for(int i=0;i<30;i++)engine_feel_step(&s,.025f,1,44,5920,.8f,3,36,3,1,0,65,1,1,&o);
    printf("RPM haptic amplitude %.3f frequency %.1f gas pulse %d\n",o.engine,o.engine_hz,o.gas_hz);
    C(o.engine>.045f&&o.engine<.08f&&o.engine_hz>90&&o.gas==1&&o.gas_hz>=27);
    o.impact=0;engine_feel_step(&s,.025f,1,44,4925,.94f,4,40,2,1,0,65,1,1,&o);C(o.impact>.02f&&o.gas_hz==39);
    o.impact=0;engine_feel_step(&s,.025f,1,55,1200,0,1,0,0,0,0,65,1,1,&o);C(o.impact==0&&o.gas==0);
    engine_feel_step(&s,.025f,1,55,1200,0,1,10,-6,0,1,65,1,1,&o);C(o.brake==1&&o.brake_hz==21);
    engine_feel_step(&s,.025f,0,0,0,0,0,0,0,0,0,65,1,1,&o);C(o.engine==0&&o.gas==0&&o.gas_hz==0);
    puts("PASS actual RPM amplitude/frequency/load, gear change kick, no cross-object kick, brake response and invalid reset");return 0;
}