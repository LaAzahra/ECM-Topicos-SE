#ifndef BLUETOOTH_APP_H
#define BLUETOOTH_APP_H

#include <stdbool.h>
#include <stdint.h>

void bluetooth_app_start(void);

void bluetooth_send_telemetry(int rpm, float tps, float ect,
                              bool ignition_on, bool clutch_pressed,
                              bool brake_pressed, bool cooling_active,
                              uint8_t drive_mode, bool launch_control,
                              bool can_ignition_cut, bool cruise_active,
                              uint8_t cruise_limit_kmh);

#endif
