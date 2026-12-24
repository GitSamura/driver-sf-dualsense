#include "feel.h"
#include <math.h>
#include <string.h>
static float clip(float x,float a,float b){return x<a?a:x>b?b:x;}
static float blend(float old,float next,float dt,float time){return old+(next-old)*dt/(time+dt);}
void feel_touch_reset(TouchFilter *s){memset(s,0,sizeof(*s));s->id=-1;}
static int axis(float v,int sensitivity){
    float a=fabsf(v);
    if(a<120.f)return 0; // ignore contact jitter
    float magnitude=clip((a-120.f)*(sensitivity/1600.f)/2500.f,0.f,1.f);
    // overcome title's stick deadzone smoothly, not a per-packet impulse
    float output=clip(sqrtf(magnitude)*30000.f,0.f,28000.f);
    return (int)(v<0?-output:output);
}
void feel_touch(TouchFilter *s,int id,int x,int y,float dt,int sensitivity,int *rx,int *ry){
    *rx=*ry=0;dt=clip(dt,0.001f,0.04f);
    if(id<0){feel_touch_reset(s);return;}
    if(!s->valid||s->id!=id){s->id=id;s->x=x;s->y=y;s->dx=s->dy=0;s->valid=1;return;}
    // velocity scaled to a reference 16 ms interval; filter across multiple USB frames.
    float vx=clip((x-s->x)*0.016f/dt,-180.f,180.f);
    float vy=clip((s->y-y)*0.016f/dt,-180.f,180.f);
    s->x=x;s->y=y;
    s->dx=blend(s->dx,vx,dt,0.045f);s->dy=blend(s->dy,vy,dt,0.045f);
    // use pixels/s equivalent; threshold 2px per 16ms
    *rx=axis(s->dx*60.f,sensitivity);
    *ry=axis(s->dy*60.f,sensitivity);
}
void feel_step(FeelState *s,float dt,int active,float gas,float brake,float game_low,float game_high,int rumble_percent,int engine_percent,int impact_percent,int gas_max,int brake_max,int pulse,FeelOut *o){
    memset(o,0,sizeof(*o));if(!active){memset(s,0,sizeof(*s));return;}
    dt=clip(dt,0.001f,0.05f);
    gas=clip(gas,0,1);brake=clip(brake,0,1);game_low=clip(game_low,0,1);game_high=clip(game_high,0,1);
    // Pedal-derived load approximation; not genuine RPM or road telemetry.
    s->engine=blend(s->engine,gas,dt,gas>s->engine?0.27f:0.14f);
    s->brake=blend(s->brake,brake,dt,0.10f);
    float now=fmaxf(game_low,game_high);
    s->impact_cooldown=fmaxf(0.f,s->impact_cooldown-dt);
    // Transient only at rising real game rumble edges. This is not a classified collision event.
    if(now>0.13f&&now-s->previous>0.08f&&s->impact_cooldown==0.f){
        s->impact=fmaxf(s->impact,clip(now*1.25f,0.15f,1.f));s->impact_cooldown=0.16f;
    }
    s->previous=now;s->impact=blend(s->impact,0,dt,0.085f);
    float gain=clip(rumble_percent/100.f,0,1);
    o->low=0.28f*sqrtf(game_low)*gain;
    o->high=0.31f*sqrtf(game_high)*gain;
    o->engine=0.22f*powf(s->engine,0.7f)*clip(engine_percent/100.f,0,1);
    o->engine_hz=35.f+72.f*s->engine;
    o->impact=0.32f*s->impact*clip(impact_percent/100.f,0,1);
    // Resistance remains light and pulses persist only briefly/on substantial pedal input.
    gas_max=(int)clip((float)gas_max,0,3);brake_max=(int)clip((float)brake_max,0,3);
    o->gas=gas_max?1:0;o->brake=brake_max?1:0;
    if(s->brake>0.60f&&brake_max>=2)o->brake=2;
    s->trigger_timer+=dt;
    if(s->trigger_timer>=0.15f){
        s->trigger_timer=0;
        s->gas_hz=pulse&&gas_max&&s->engine>0.30f?(s->engine>0.80f?42:(s->engine>0.55f?32:22)):0;
        s->brake_hz=pulse&&brake_max&&s->brake>0.55f&&s->impact>0.25f?30:0;
    }
    if(gas<0.08f)s->gas_hz=0;
    if(brake<0.12f||s->impact<0.12f)s->brake_hz=0;
    if(pulse&&s->gas_hz){o->gas=gas_max>=2&&s->engine>0.72f?2:1;o->gas_hz=s->gas_hz;}
    if(pulse&&s->brake_hz){o->brake=brake_max>=2?2:1;o->brake_hz=s->brake_hz;}
}




// Uses only fresh in-game vehicle samples. No pedal-derived engine, road or ABS sound.
// The accelerometer-like response is based on actual observed change of speed.
void vehicle_feel_step(VehicleFeelState *s,float dt,int active,unsigned sample_tick,float speed,float damage,float collision_time,float vehicle_id,float gas,float brake,float game_low,float game_high,int rumble_percent,int impact_percent,int gas_max,int brake_max,FeelOut *o){
    memset(o,0,sizeof(*o));
    if(!active||!sample_tick||!isfinite(speed)||!isfinite(damage)||!isfinite(collision_time)){
        memset(s,0,sizeof(*s));return;
    }
    dt=clip(dt,0.001f,0.05f);
    speed=fabsf(speed);gas=clip(gas,0,1);brake=clip(brake,0,1);
    float gain=clip(rumble_percent/100.f,0,1);
    o->low=.28f*sqrtf(clip(game_low,0,1))*gain;
    o->high=.31f*sqrtf(clip(game_high,0,1))*gain;
    s->impact=blend(s->impact,0,dt,.065f);
    if(!s->initialized || (vehicle_id!=0 && s->vehicle_id!=0 && vehicle_id!=s->vehicle_id)){
        memset(s,0,sizeof(*s));s->initialized=1;s->speed=speed;s->damage=damage;s->collision_time=collision_time;s->vehicle_id=vehicle_id;s->tick=sample_tick;
    }else if(sample_tick!=s->tick){
        unsigned age=sample_tick-s->tick;
        if(age>250){s->accel=0;s->impact=0;}
        else{
            float sample_dt=clip(age/1000.f,.025f,.25f);
            float a=clip((speed-s->speed)/sample_dt,-30,30);
            s->accel=blend(s->accel,a,sample_dt,.18f);
            // Real game collision timestamp, not a rising rumble heuristic.
            if(collision_time>0 && collision_time>s->collision_time+.0001f){
                float damage_delta=clip(damage-s->damage,0,.4f);
                float speed_loss=clip(s->speed-speed,0,18.f);
                float strength=clip(.06f+damage_delta*.45f+speed_loss*.006f,.06f,.20f);
                s->impact=fmaxf(s->impact,strength);
            }
        }
        s->speed=speed;s->damage=damage;s->collision_time=collision_time;s->vehicle_id=vehicle_id;s->tick=sample_tick;
    }
    o->impact=s->impact*clip(impact_percent/100.f,0,1);
    // Dynamic resistance comes from actual speed and acceleration, pedal only selects which trigger is used.
    // 0/1/2 bounded force; no made-up engine/ABS pulse.
    if(gas_max>0 && gas>.12f && (speed>.6f||s->accel>.6f)){
        if(s->accel>(s->gas_force==2?2.5f:4.0f)&&gas>.55f&&gas_max>=2)s->gas_force=2;
        else s->gas_force=1;
    }else s->gas_force=0;
    if(brake_max>0 && brake>.10f && speed>1.5f){
        if(s->accel<(s->brake_force==2?-2.3f:-3.8f)&&brake>.40f&&brake_max>=2)s->brake_force=2;
        else s->brake_force=1;
    }else s->brake_force=0;
    o->gas=s->gas_force;o->brake=s->brake_force;
}
// Genuine RPM/load/gear data, provided only after strict player-source matching.
// Engine output follows crankshaft rotations (RPM/60) with a gentle bounded amplitude.
// Gear changes create brief tactile accent, rather than a permanently stiff trigger.
void engine_feel_step(EngineFeelState *s,float dt,int valid,unsigned object,float rpm,float load,float gear,float speed,float accel,float gas,float brake,int engine_percent,int trigger_enabled,int pulse_enabled,FeelOut *o){
    o->gas=0;o->gas_hz=0;o->engine=0;o->engine_hz=0;o->brake_hz=0;
    if(!valid||!object||!isfinite(rpm)||!isfinite(load)||!isfinite(gear)){memset(s,0,sizeof(*s));return;}
    dt=clip(dt,.001f,.05f);rpm=clip(rpm,0,12000);load=clip(load,-1,1);
    int g=(int)roundf(gear);
    if(!s->initialized||s->object!=object){
        memset(s,0,sizeof(*s));s->object=object;s->initialized=1;s->rpm=rpm;s->load=load;s->gear=g;
    }else{
        s->rpm=blend(s->rpm,rpm,dt,.075f);s->load=blend(s->load,load,dt,.12f);
        if(g!=s->gear&&fabsf(speed)>3.f&&g>=1&&s->gear>=1)s->gear_kick=.15f;
        s->gear=g;
    }
    float gain=clip(engine_percent/100.f,0,1);
    // Idle subtle, higher actual engine load/revs increase tactile engine feel; no pedal-based RPM estimate.
    if(s->rpm>250){
        float normalized=clip((s->rpm-700)/6500.f,0,1);
        o->engine=(.018f+.04f*normalized+.055f*fmaxf(0,s->load))*gain;
        o->engine_hz=clip(s->rpm/60.f,30.f,110.f);
    }
    if(s->gear_kick>0){
        o->impact=fmaxf(o->impact,.045f*gain*(s->gear_kick/.15f));
        s->gear_kick=fmaxf(0,s->gear_kick-dt);
    }
    if(!trigger_enabled)return;
    // Moving, real engine load controls R2 pulse, not a continuous resistance wall.
    // Quantized measured-RPM band and slow change interval avoids packet-to-packet chatter.
    s->timer+=dt;
    if(s->timer>=.12f){s->timer=0;s->gas_hz=0;
        if(pulse_enabled&&s->rpm>700&&s->load>.10f){
            s->gas_hz=(int)clip(roundf(s->rpm/180.f/3.f)*3.f,15.f,42.f);
        }
    }
    if(gas>.12f&&s->load>.07f&&pulse_enabled&&s->gas_hz>0){o->gas=1;o->gas_hz=s->gas_hz;}
    if(gas>.12f&&pulse_enabled&&s->gear_kick>.055f){o->gas=1;o->gas_hz=39;}
    // Brake feedback follows actual deceleration, not simulated ABS. Little/no static resistance.
    o->brake=0;
    if(brake>.18f&&fabsf(speed)>2.f&&accel<-.8f){
        o->brake=1;
        if(pulse_enabled&&accel<-4.0f)o->brake_hz=21;
    }
}