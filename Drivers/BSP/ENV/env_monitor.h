#ifndef __ENV_MONITOR_H
#define __ENV_MONITOR_H

#include "./SYSTEM/sys/sys.h"

typedef enum
{
    ENV_DIGITAL_SENSOR_INTERNAL_TEMP = 0
} EnvDigitalSensorType_t;

typedef struct
{
    float temperature;
    float light;
    uint8_t temperature_valid;
    uint8_t light_valid;
    uint8_t digital_sensor_online;
    EnvDigitalSensorType_t digital_sensor_type;
} EnvSensorSample_t;

void env_bsp_init(void);
uint8_t env_bsp_sample(EnvSensorSample_t *sample);
const char *env_bsp_get_sensor_name(EnvDigitalSensorType_t sensor_type);

#endif
