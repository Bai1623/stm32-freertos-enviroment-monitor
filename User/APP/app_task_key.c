#include "./APP/app_task_key.h"
#include "./APP/app_event.h"
#include "./APP/app_config.h"
#include "./BSP/KEY/key.h"

static void App_TaskKeyPollLocalKeys(void)
{
    static uint8_t key2_last_pressed = 0U;
    uint8_t key2_pressed;

    key2_pressed = key_is_event_active(KEY_EVENT_KEY2_PRESS);
    if ((key2_pressed != 0U) && (key2_last_pressed == 0U))
    {
        key_set_pending_event(KEY_EVENT_KEY2_PRESS);
    }

    key2_last_pressed = key2_pressed;
}

void App_TaskKey(void *pv_parameters)
{
    KeyEvent_t key_event;

    (void)pv_parameters;

    while (1)
    {
        (void)xSemaphoreTake(g_xKeySem, pdMS_TO_TICKS(APP_KEY_SCAN_PERIOD_MS));
        App_TaskKeyPollLocalKeys();

        while ((key_event = key_get_pending_event()) != KEY_EVENT_NONE)
        {
            vTaskDelay(pdMS_TO_TICKS(APP_KEY_DEBOUNCE_MS));

            if (key_is_event_active(key_event) == 0U)
            {
                continue;
            }

            while (key_is_event_active(key_event) != 0U)
            {
                vTaskDelay(pdMS_TO_TICKS(10));
            }

            if (App_ApplyKeyEvent(key_event) == pdPASS)
            {
                (void)App_PublishLatestEnvData(0U);
            }
        }
    }
}
