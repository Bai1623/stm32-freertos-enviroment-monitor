#include "./BSP/KEY/key.h"

#define KEY0_GPIO_PORT                   GPIOE
#define KEY0_GPIO_PIN                    GPIO_PIN_4
#define KEY0_GPIO_CLK_ENABLE()           do { __HAL_RCC_GPIOE_CLK_ENABLE(); } while (0)

#define KEY1_GPIO_PORT                   GPIOE
#define KEY1_GPIO_PIN                    GPIO_PIN_3
#define KEY1_GPIO_CLK_ENABLE()           do { __HAL_RCC_GPIOE_CLK_ENABLE(); } while (0)

#define KEY2_GPIO_PORT                   GPIOE
#define KEY2_GPIO_PIN                    GPIO_PIN_2
#define KEY2_GPIO_CLK_ENABLE()           do { __HAL_RCC_GPIOE_CLK_ENABLE(); } while (0)

#define WKUP_GPIO_PORT                   GPIOA
#define WKUP_GPIO_PIN                    GPIO_PIN_0
#define WKUP_GPIO_CLK_ENABLE()           do { __HAL_RCC_GPIOA_CLK_ENABLE(); } while (0)

static volatile uint8_t g_key_pending_flags = 0U;

static uint8_t key_event_to_mask(KeyEvent_t key_event)
{
    switch (key_event)
    {
        case KEY_EVENT_KEY0_PRESS:
            return 0x01U;

        case KEY_EVENT_KEY1_PRESS:
            return 0x02U;

        case KEY_EVENT_KEY2_PRESS:
            return 0x04U;

        case KEY_EVENT_WKUP_PRESS:
            return 0x08U;

        default:
            return 0U;
    }
}

void key_init(void)
{
    GPIO_InitTypeDef gpio_init_struct = {0};

    KEY0_GPIO_CLK_ENABLE();
    KEY1_GPIO_CLK_ENABLE();
    KEY2_GPIO_CLK_ENABLE();
    WKUP_GPIO_CLK_ENABLE();

    gpio_init_struct.Pin = KEY0_GPIO_PIN | KEY1_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_FALLING;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &gpio_init_struct);

    gpio_init_struct.Pin = KEY2_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &gpio_init_struct);

    gpio_init_struct.Pin = WKUP_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_RISING;
    gpio_init_struct.Pull = GPIO_PULLDOWN;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(WKUP_GPIO_PORT, &gpio_init_struct);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);

    HAL_NVIC_SetPriority(EXTI3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);

    HAL_NVIC_SetPriority(EXTI4_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
}

KeyEvent_t key_get_pending_event(void)
{
    KeyEvent_t key_event = KEY_EVENT_NONE;

    if (g_key_pending_flags & 0x01U)
    {
        key_event = KEY_EVENT_KEY0_PRESS;
        g_key_pending_flags &= (uint8_t)(~0x01U);
    }
    else if (g_key_pending_flags & 0x02U)
    {
        key_event = KEY_EVENT_KEY1_PRESS;
        g_key_pending_flags &= (uint8_t)(~0x02U);
    }
    else if (g_key_pending_flags & 0x04U)
    {
        key_event = KEY_EVENT_KEY2_PRESS;
        g_key_pending_flags &= (uint8_t)(~0x04U);
    }
    else if (g_key_pending_flags & 0x08U)
    {
        key_event = KEY_EVENT_WKUP_PRESS;
        g_key_pending_flags &= (uint8_t)(~0x08U);
    }

    return key_event;
}

void key_set_pending_event(KeyEvent_t key_event)
{
    uint8_t mask = key_event_to_mask(key_event);

    if (mask != 0U)
    {
        g_key_pending_flags |= mask;
    }
}

void key_set_pending_event_from_isr(KeyEvent_t key_event)
{
    key_set_pending_event(key_event);
}

uint8_t key_is_event_active(KeyEvent_t key_event)
{
    switch (key_event)
    {
        case KEY_EVENT_KEY0_PRESS:
            return (HAL_GPIO_ReadPin(KEY0_GPIO_PORT, KEY0_GPIO_PIN) == GPIO_PIN_RESET) ? 1U : 0U;

        case KEY_EVENT_KEY1_PRESS:
            return (HAL_GPIO_ReadPin(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == GPIO_PIN_RESET) ? 1U : 0U;

        case KEY_EVENT_KEY2_PRESS:
            return (HAL_GPIO_ReadPin(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == GPIO_PIN_RESET) ? 1U : 0U;

        case KEY_EVENT_WKUP_PRESS:
            return (HAL_GPIO_ReadPin(WKUP_GPIO_PORT, WKUP_GPIO_PIN) == GPIO_PIN_SET) ? 1U : 0U;

        default:
            return 0U;
    }
}
