#include "stm32f4xx_it.h"
#include "stm32f4xx_hal.h"
#include "./BSP/KEY/key.h"
#include "./APP/app_event.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

extern void xPortSysTickHandler(void);

static void App_KeyIRQHandler(uint16_t gpio_pin, KeyEvent_t key_event)
{
    BaseType_t x_higher_priority_task_woken = pdFALSE;

    if (__HAL_GPIO_EXTI_GET_IT(gpio_pin) != RESET)
    {
        key_set_pending_event_from_isr(key_event);

        if (g_xKeySem != NULL)
        {
            xSemaphoreGiveFromISR(g_xKeySem, &x_higher_priority_task_woken);
        }

        __HAL_GPIO_EXTI_CLEAR_IT(gpio_pin);
        portYIELD_FROM_ISR(x_higher_priority_task_woken);
    }
}

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

void DebugMon_Handler(void)
{
}

void SysTick_Handler(void)
{
    HAL_IncTick();

    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        xPortSysTickHandler();
    }
}

void EXTI0_IRQHandler(void)
{
    App_KeyIRQHandler(GPIO_PIN_0, KEY_EVENT_WKUP_PRESS);
}

void EXTI3_IRQHandler(void)
{
    App_KeyIRQHandler(GPIO_PIN_3, KEY_EVENT_KEY1_PRESS);
}

void EXTI4_IRQHandler(void)
{
    App_KeyIRQHandler(GPIO_PIN_4, KEY_EVENT_KEY0_PRESS);
}
