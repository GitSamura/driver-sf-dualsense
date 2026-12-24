#include "ds.h"
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
    DsDevice d;XINPUT_GAMEPAD s={0};unsigned char raw[64]={0};raw[0]=1;raw[1]=0;raw[2]=0;raw[3]=255;raw[4]=128;raw[5]=77;raw[6]=200;raw[8]=0x20|1;
    ds_decode(raw,&s);
    if(s.sThumbLX!=-32768||s.sThumbLY!=32767||s.sThumbRX!=32767||s.bLeftTrigger!=77||s.bRightTrigger!=200||(s.wButtons&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT))!=(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT)){puts("synthetic decoder FAIL");return 2;}
    ds_build_effect(raw,64,100,20,3,2,1,2,3);
    if(raw[0]!=2||raw[1]!=15||raw[11]!=0x21||raw[22]!=0x21||raw[45]!=1||raw[47]!=3){puts("synthetic output FAIL");return 3;}
    int id=0,x=0,y=0; raw[0]=1;raw[33]=5;raw[34]=0xc0;raw[35]=0x23;raw[36]=0x19;raw[37]=0x80; if(!ds_touch(raw,&id,&x,&y)||id!=5||x!=960||y!=402){printf("Touchpad decode FAIL %d %d %d\n",id,x,y);return 7;} raw[37]=0; if(ds_touch(raw,&id,&x,&y)){puts("Two-contact suppression FAIL");return 8;} puts("synthetic decoder, output and touchpad checks PASS");
    if(argc>1&&!strcmp(argv[1],"--synthetic"))return 0;
    if(!ds_open(&d)){puts("USB DualSense HID interface not available");return 4;}
    printf("USB DualSense VID 054C PID 0CE6; input %u, output %u bytes\n",d.in_len,d.out_len);
    if(argc>1&&!strcmp(argv[1],"--reset")){int ok=ds_effect(&d,0,0,0,0,0,0,25);printf("Reset write=%d\n",ok);ds_close(&d);return ok?0:6;}
    int got=0;for(int i=0;i<100&&!got;i++){int n=ds_read(&d,10,&s);if(n<0)break;if(n>0)got=1;}
    printf("Input actual=%d axes=%d,%d,%d,%d triggers=%u,%u buttons=0x%04x\n",got,s.sThumbLX,s.sThumbLY,s.sThumbRX,s.sThumbRY,s.bLeftTrigger,s.bRightTrigger,s.wButtons);
    if(argc>1&&!strcmp(argv[1],"--panel-test")){int ok=ds_light_setup(&d);printf("LED setup=%d\n",ok);ok&=ds_effect_panel(&d,0,0,3,2,0,0,160,1,4,1);Sleep(450);ok&=ds_effect_panel(&d,0,0,3,2,0,210,0,1,14,1);Sleep(450);ok&=ds_effect_panel(&d,0,0,3,2,220,10,5,1,31,1);Sleep(450);int reset=ds_effect(&d,0,0,0,0,0,0,25);printf("Panel/trigger writes=%d reset=%d\n",ok,reset);ds_close(&d);return ok&&reset?0:9;}
    if(argc>1&&!strcmp(argv[1],"--effects")){
        int wrote=ds_effect(&d,24,16,2,1,0,100,190);printf("Gentle 700ms output write=%d\n",wrote);Sleep(700);int reset=ds_effect(&d,0,0,0,0,0,0,25);printf("Reset write=%d\n",reset);if(!wrote||!reset){ds_close(&d);return 6;}
    }
    ds_close(&d);return got?0:5;
}



