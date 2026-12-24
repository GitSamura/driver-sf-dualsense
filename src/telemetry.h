#ifndef DRIVER_TELEMETRY_H
#define DRIVER_TELEMETRY_H
#include <windows.h>
typedef struct {DWORD tick; int valid, driving, in_zap, paused; float speed, damage, collision_time, vehicle_id; } DriverTelemetry;
int telemetry_install(void (*log)(const char*));
DriverTelemetry telemetry_read(void);
#endif