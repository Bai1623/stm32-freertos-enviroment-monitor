#include <stdio.h>
#include <string.h>
#include "./APP/app_task_uartlog.h"
#include "./APP/app_config.h"
#include "./APP/app_event.h"
#include "./SYSTEM/usart/usart.h"

static void App_UartFormatValue(char *buffer, uint32_t capacity, float value, uint8_t valid, const char *suffix)
{
    if (valid == 0U)
    {
        (void)snprintf(buffer, capacity, "N/A");
    }
    else
    {
        (void)snprintf(buffer, capacity, "%.1f%s", value, suffix);
    }
}

static uint8_t App_UartParseUnsigned(const char *text, uint32_t *value)
{
    uint32_t number = 0U;
    uint32_t digit;

    if (*text == '\0')
    {
        return 0U;
    }

    while (*text >= '0' && *text <= '9')
    {
        digit = (uint32_t)(*text - '0');
        if (number > (UINT32_MAX - digit) / 10U)
        {
            return 0U;
        }
        number = number * 10U + digit;
        text++;
    }

    if (*text != '\0')
    {
        return 0U;
    }

    *value = number;
    return 1U;
}

static void App_UartReplyStatus(void)
{
    EnvData_t data;
    char temperature[16];
    char light[16];

    if (App_GetEnvData(&data, pdMS_TO_TICKS(20)) != pdPASS)
    {
        printf("ERR BUSY\r\n");
        return;
    }

    App_UartFormatValue(temperature, sizeof(temperature), data.temperature, data.temperature_valid, "C");
    App_UartFormatValue(light, sizeof(light), data.light, data.light_valid, "%");

    printf("STATUS TICK=%lu TEMP=%s LIGHT=%s ALARM=%u REASON=%u AUTO=%u THIGH=%.1f LLOW=%.0f\r\n",
           (unsigned long)data.tick, temperature, light,
           (unsigned int)data.alarm_flag, (unsigned int)data.alarm_reason,
           (unsigned int)data.alarm_auto_enable, data.alarm_temp_high_c,
           data.alarm_light_low_percent);
}

static void App_UartHandleLine(const char *line)
{
    static const char set_light[] = "SET LIGHT ";
    uint32_t value;

    if (strcmp(line, "GET STATUS") == 0)
    {
        App_UartReplyStatus();
    }
    else if (strncmp(line, set_light, sizeof(set_light) - 1U) == 0)
    {
        if ((App_UartParseUnsigned(line + sizeof(set_light) - 1U, &value) == 0U) ||
            (value < (uint32_t)APP_ALARM_LIGHT_LOW_MIN_PERCENT) ||
            (value > (uint32_t)APP_ALARM_LIGHT_LOW_MAX_PERCENT))
        {
            printf("ERR LIGHT_RANGE %lu..%lu\r\n",
                   (unsigned long)APP_ALARM_LIGHT_LOW_MIN_PERCENT,
                   (unsigned long)APP_ALARM_LIGHT_LOW_MAX_PERCENT);
        }
        else if (App_SetLightThreshold(value) != pdPASS)
        {
            printf("ERR BUSY\r\n");
        }
        else
        {
            printf("OK LIGHT=%lu\r\n", (unsigned long)value);
        }
    }
    else
    {
        printf("ERR UNKNOWN_COMMAND\r\n");
    }
}

void App_TaskUartLog(void *pv_parameters)
{
    char line[USART_REC_LEN];
    UsartLineStatus_t status;

    (void)pv_parameters;

    while (1)
    {
        status = usart_try_read_line(line, sizeof(line));
        if (status == USART_LINE_READY)
        {
            App_UartHandleLine(line);
        }
        else if (status == USART_LINE_INVALID)
        {
            printf("ERR RX_LINE\r\n");
        }

        vTaskDelay(pdMS_TO_TICKS(APP_UART_POLL_PERIOD_MS));
    }
}
