#include <stdio.h>
#include "./APP/app_task_uartlog.h"
#include "./APP/app_event.h"

static const char *App_LogGetAlarmReason(const EnvData_t *data)
{
    switch (data->alarm_reason)
    {
        case APP_ALARM_REASON_NONE:
            return "NONE";

        case APP_ALARM_REASON_MANUAL:
            return "MANUAL";

        case APP_ALARM_REASON_TEMP_HIGH:
            return "TEMP HIGH";

        case APP_ALARM_REASON_LIGHT_LOW:
            return "LIGHT LOW";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_TEMP_HIGH):
            return "MANUAL+TEMP";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_LIGHT_LOW):
            return "MANUAL+LIGHT";

        case (APP_ALARM_REASON_TEMP_HIGH | APP_ALARM_REASON_LIGHT_LOW):
            return "TEMP+LIGHT";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_TEMP_HIGH | APP_ALARM_REASON_LIGHT_LOW):
            return "MANUAL+T+L";

        default:
            return "UNKNOWN";
    }
}

static void App_LogFormatValue(char *buf, uint32_t buf_size, float value, uint8_t valid, const char *suffix)
{
    if ((buf == NULL) || (buf_size == 0U))
    {
        return;
    }

    if (valid == 0U)
    {
        snprintf(buf, buf_size, "N/A");
    }
    else
    {
        snprintf(buf, buf_size, "%.1f%s", value, suffix);
    }
}

void App_TaskUartLog(void *pv_parameters)
{
    EnvData_t recv_data;
    char temp_buf[16];
    char light_buf[16];

    (void)pv_parameters;

    while (1)
    {
        if (xQueueReceive(g_xQueueSensorToLog, &recv_data, portMAX_DELAY) == pdTRUE)
        {
            App_LogFormatValue(temp_buf, sizeof(temp_buf), recv_data.temperature, recv_data.temperature_valid, "C");
            App_LogFormatValue(light_buf, sizeof(light_buf), recv_data.light, recv_data.light_valid, "%");

            printf("[LOG] Tick=%lu Sensor=%s Online=%u Temp=%s Light=%s Page=%u Alarm=%u Manual=%u Auto=%u Reason=%s THigh=%.1fC LLow=%.0f%% Menu=%u Item=%u\r\n",
                   (unsigned long)recv_data.tick,
                   env_bsp_get_sensor_name(recv_data.sensor_type),
                   recv_data.sensor_online,
                   temp_buf,
                   light_buf,
                   recv_data.page,
                   recv_data.alarm_flag,
                   recv_data.alarm_manual,
                   recv_data.alarm_auto_enable,
                   App_LogGetAlarmReason(&recv_data),
                   recv_data.alarm_temp_high_c,
                   recv_data.alarm_light_low_percent,
                   recv_data.menu_active,
                   (unsigned int)recv_data.menu_item);
        }
    }
}
