#include <stdio.h>
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/KEY/key.h"
#include "./BSP/ENV/env_monitor.h"
#include "./APP/app_main.h"
#include "FreeRTOS.h"
#include "task.h"

int main(void)
{
    HAL_Init();
    sys_stm32_clock_init(336, 8, 2, 7);
    delay_init(168);

    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

    usart_init(115200);
    led_init();
    beep_init();
    key_init();
    lcd_init();
    env_bsp_init();

    lcd_clear(WHITE);
    lcd_show_string(20, 30, 260, 24, 24, "STM32F407 + FreeRTOS", RED);
    lcd_show_string(20, 70, 260, 16, 16, "Environment Monitor", BLUE);
    lcd_show_string(20, 100, 260, 16, 16, "Creating tasks...", BLUE);

    printf("\r\n==== Env Monitor System Start ====\r\n");

    if (App_TaskCreate() != pdPASS)
    {
        lcd_show_string(20, 140, 260, 16, 16, "Task create failed!", RED);
        printf("Task create failed.\r\n");

        while (1)
        {
            LED0_TOGGLE();
            delay_ms(200);
        }
    }

    vTaskStartScheduler();

    lcd_show_string(20, 140, 260, 16, 16, "Scheduler start failed!", RED);
    printf("Scheduler start failed.\r\n");

    while (1)
    {
        LED1_TOGGLE();
        delay_ms(200);
    }
}
