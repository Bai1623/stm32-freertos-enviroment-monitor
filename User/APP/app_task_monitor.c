#include "./APP/app_task_monitor.h"
#include "./APP/app_event.h"
#include "./APP/app_config.h"
#include "./BSP/LED/led.h"
#include "./BSP/BEEP/beep.h"

void App_TaskMonitor(void *pv_parameters)
{
    EnvData_t env_data;
    uint8_t led1_state;
    uint8_t beep_state = 0U;

    (void)pv_parameters;

    while (1)
    {
        LED0_TOGGLE();

        if (App_GetEnvData(&env_data, 0U) == pdPASS)
        {
            led1_state = (env_data.alarm_flag != 0U) ? 0U : 1U;
            LED1(led1_state);

            if (env_data.alarm_flag != 0U)
            {
                beep_state = (uint8_t)(beep_state ? 0U : 1U);
                BEEP(beep_state);
            }
            else
            {
                beep_state = 0U;
                BEEP(0);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(APP_MONITOR_PERIOD_MS));
    }
}
