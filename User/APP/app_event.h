#ifndef __APP_EVENT_H
#define __APP_EVENT_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "./BSP/KEY/key.h"
#include "./BSP/ENV/env_monitor.h"

#define APP_ALARM_REASON_NONE               0x00U
#define APP_ALARM_REASON_MANUAL             0x01U
#define APP_ALARM_REASON_TEMP_HIGH          0x02U
#define APP_ALARM_REASON_LIGHT_LOW          0x04U
#define APP_ALARM_HISTORY_PAGE_SIZE         4U

typedef enum
{
    APP_MENU_ITEM_TEMP_HIGH = 0,
    APP_MENU_ITEM_LIGHT_LOW,
    APP_MENU_ITEM_COUNT
} AppMenuItem_t;

typedef struct
{
    float temperature;
    float light;
    uint8_t temperature_valid;
    uint8_t light_valid;
    uint8_t sensor_online;
    EnvDigitalSensorType_t sensor_type;
    uint8_t page;
    uint8_t alarm_manual;
    uint8_t alarm_auto_enable;
    uint8_t alarm_flag;
    uint8_t alarm_reason;
    float alarm_temp_high_c;
    float alarm_light_low_percent;
    uint8_t menu_active;
    AppMenuItem_t menu_item;
    uint32_t tick;
} EnvData_t;

typedef struct
{
    uint32_t sequence;
    TickType_t tick;
    float light;
    uint8_t active;
    uint8_t light_valid;
} AppAlarmRecord_t;

typedef struct
{
    AppAlarmRecord_t records[APP_ALARM_HISTORY_PAGE_SIZE];
    uint32_t oldest_sequence;
    uint32_t next_sequence;
    uint8_t count;
} AppAlarmHistoryPage_t;

extern QueueHandle_t g_xQueueSensorToDisplay;
extern SemaphoreHandle_t g_xKeySem;
extern SemaphoreHandle_t g_xEnvDataMutex;
extern EnvData_t g_envData;

BaseType_t App_EventInit(void);
BaseType_t App_UpdateEnvSample(const EnvSensorSample_t *sample);
BaseType_t App_ApplyKeyEvent(KeyEvent_t key_event);
BaseType_t App_GetEnvData(EnvData_t *out_data, TickType_t x_ticks_to_wait);
BaseType_t App_PublishLatestEnvData(void);
BaseType_t App_SetLightThreshold(uint32_t percent);
BaseType_t App_GetAlarmHistory(uint32_t from_sequence, AppAlarmHistoryPage_t *page);

#endif
