#include <stdio.h>
#include <stdint.h>
#include "./APP/app_main.h"
#include "./APP/app_event.h"
#include "./APP/app_config.h"
#include "./APP/app_task_sensor.h"
#include "./APP/app_task_display.h"
#include "./APP/app_task_uartlog.h"
#include "./APP/app_task_key.h"
#include "./APP/app_task_monitor.h"
#include "./BSP/LED/led.h"
#include "task.h"

static BaseType_t App_CreateOneTask(TaskFunction_t task_code,
                                    const char * const task_name,
                                    uint16_t stack_depth,
                                    UBaseType_t priority)
{
    if (xTaskCreate(task_code, task_name, stack_depth, NULL, priority, NULL) != pdPASS)
    {
        printf("Create task failed: %s\r\n", task_name);
        return pdFAIL;
    }

    return pdPASS;
}

BaseType_t App_TaskCreate(void)
{
    if (App_EventInit() != pdPASS)
    {
        printf("App_EventInit failed.\r\n");
        return pdFAIL;
    }

    if (App_CreateOneTask(App_TaskSensor, "TaskSensor", APP_TASK_STACK_SENSOR, APP_TASK_PRIO_SENSOR) != pdPASS)
    {
        return pdFAIL;
    }

    if (App_CreateOneTask(App_TaskDisplay, "TaskDisplay", APP_TASK_STACK_DISPLAY, APP_TASK_PRIO_DISPLAY) != pdPASS)
    {
        return pdFAIL;
    }

    if (App_CreateOneTask(App_TaskUartLog, "TaskUartService", APP_TASK_STACK_UARTLOG, APP_TASK_PRIO_UARTLOG) != pdPASS)
    {
        return pdFAIL;
    }

    if (App_CreateOneTask(App_TaskKey, "TaskKey", APP_TASK_STACK_KEY, APP_TASK_PRIO_KEY) != pdPASS)
    {
        return pdFAIL;
    }

    if (App_CreateOneTask(App_TaskMonitor, "TaskMonitor", APP_TASK_STACK_MONITOR, APP_TASK_PRIO_MONITOR) != pdPASS)
    {
        return pdFAIL;
    }

    return pdPASS;
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    LED0(0);
    LED1(1);

    while (1)
    {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t x_task, char *pc_task_name)
{
    (void)x_task;
    (void)pc_task_name;

    taskDISABLE_INTERRUPTS();
    LED0(1);
    LED1(0);

    while (1)
    {
    }
}
