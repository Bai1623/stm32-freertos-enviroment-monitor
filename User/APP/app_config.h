#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#define APP_SENSOR_PERIOD_MS                 200U
#define APP_MONITOR_PERIOD_MS                500U
#define APP_KEY_DEBOUNCE_MS                  20U
#define APP_KEY_SCAN_PERIOD_MS               20U

#define APP_ALARM_AUTO_ENABLE_DEFAULT        1U
#define APP_ALARM_TEMP_HIGH_C                50.0f
#define APP_ALARM_LIGHT_LOW_PERCENT          15.0f
#define APP_ALARM_LIGHT_HYSTERESIS_PERCENT    5.0f

#define APP_ALARM_TEMP_HIGH_MIN_C            30.0f
#define APP_ALARM_TEMP_HIGH_MAX_C            90.0f
#define APP_ALARM_TEMP_HIGH_STEP_C           1.0f

#define APP_ALARM_LIGHT_LOW_MIN_PERCENT      5.0f
#define APP_ALARM_LIGHT_LOW_MAX_PERCENT      95.0f
#define APP_ALARM_LIGHT_LOW_STEP_PERCENT     5.0f

#define APP_DISPLAY_QUEUE_LENGTH             1U
#define APP_UART_POLL_PERIOD_MS               10U
#define APP_ALARM_HISTORY_CAPACITY            32U

#define APP_DISPLAY_PAGE_COUNT               3U
#define APP_DISPLAY_PAGE_CONFIG              2U

#define APP_TASK_STACK_SENSOR                256U
#define APP_TASK_STACK_DISPLAY               512U
#define APP_TASK_STACK_UARTLOG               512U
#define APP_TASK_STACK_KEY                   256U
#define APP_TASK_STACK_MONITOR               128U

#define APP_TASK_PRIO_SENSOR                 4U
#define APP_TASK_PRIO_DISPLAY                3U
#define APP_TASK_PRIO_UARTLOG                2U
#define APP_TASK_PRIO_KEY                    5U
#define APP_TASK_PRIO_MONITOR                1U

#endif
