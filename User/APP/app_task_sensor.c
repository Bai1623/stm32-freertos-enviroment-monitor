#include "./APP/app_task_sensor.h"
#include "./APP/app_event.h"
#include "./APP/app_config.h"
#include "./BSP/ENV/env_monitor.h"

void App_TaskSensor(void *pv_parameters)
{
    TickType_t x_last_wake_time;
    EnvSensorSample_t sample;

    (void)pv_parameters;

    x_last_wake_time = xTaskGetTickCount();

    while (1)
    {
        if (env_bsp_sample(&sample) != 0U)
        {
            if (App_UpdateEnvSample(&sample) == pdPASS)
            {
                (void)App_PublishLatestEnvData(0U);
            }
        }

        vTaskDelayUntil(&x_last_wake_time, pdMS_TO_TICKS(APP_SENSOR_PERIOD_MS));
    }
}
