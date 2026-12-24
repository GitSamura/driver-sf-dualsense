#ifndef DS_FEEL_H
#define DS_FEEL_H
typedef struct {float dx,dy;int id,x,y;int valid;} TouchFilter;
void feel_touch_reset(TouchFilter *s);
void feel_touch(TouchFilter *s,int id,int x,int y,float dt,int sensitivity,int *rx,int *ry);
typedef struct {
    float engine,brake,impact,previous,impact_cooldown;
    int gas_hz,brake_hz;
    float trigger_timer;
} FeelState;
typedef struct {float low,high,engine,engine_hz,impact;int gas,brake,gas_hz,brake_hz;} FeelOut;
void feel_step(FeelState *s,float dt,int active,float gas,float brake,float game_low,float game_high,int rumble_percent,int engine_percent,int impact_percent,int gas_max,int brake_max,int trigger_pulse,FeelOut *o);
typedef struct {
    unsigned tick;
    int initialized,gas_force,brake_force;
    float speed,damage,collision_time,vehicle_id,accel,impact;
} VehicleFeelState;
void vehicle_feel_step(VehicleFeelState *s,float dt,int active,unsigned sample_tick,float speed,float damage,float collision_time,float vehicle_id,float gas,float brake,float game_low,float game_high,int rumble_percent,int impact_percent,int gas_max,int brake_max,FeelOut *o);
typedef struct {unsigned object;int gear,gas_hz;float rpm,load,gear_kick,timer;unsigned initialized;} EngineFeelState;
void engine_feel_step(EngineFeelState *s,float dt,int valid,unsigned object,float rpm,float load,float gear,float speed,float accel,float gas,float brake,int engine_percent,int trigger_enabled,int pulse_enabled,FeelOut *o);
#endif

