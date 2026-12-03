#include "./APP/app_event.h"
#include "./APP/app_config.h"

#define APP_CFG_FLASH_ADDR                    0x080E0000U
#define APP_CFG_FLASH_SECTOR                  11U
#define APP_CFG_FLASH_KEY1                    0x45670123U
#define APP_CFG_FLASH_KEY2                    0xCDEF89ABU
#define APP_CFG_FLASH_MAGIC                   0x41504346U
#define APP_CFG_FLASH_VERSION                 0x00010001U
#define APP_CFG_FLASH_GUARD_MAX               0x00FFFFFFU
#define APP_CFG_FLASH_STATUS_FLAGS            (FLASH_SR_EOP | FLASH_SR_SOP | FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR)
#define APP_CFG_FLASH_WORD_COUNT              5U

typedef struct
{
    uint32_t magic;
    uint32_t version;
    uint32_t alarm_temp_high_c_bits;
    uint32_t alarm_light_low_percent_bits;
    uint32_t checksum;
} AppPersistThresholds_t;

QueueHandle_t g_xQueueSensorToDisplay = NULL;
SemaphoreHandle_t g_xKeySem = NULL;
SemaphoreHandle_t g_xEnvDataMutex = NULL;
EnvData_t g_envData = {0};

static AppAlarmRecord_t g_alarmHistory[APP_ALARM_HISTORY_CAPACITY];
static uint32_t g_alarmNextSequence = 1U;
static uint32_t g_alarmHistoryCount = 0U;

static uint32_t App_FloatToBits(float value)
{
    union
    {
        float f;
        uint32_t u32;
    } caster;

    caster.f = value;
    return caster.u32;
}

static float App_BitsToFloat(uint32_t value)
{
    union
    {
        float f;
        uint32_t u32;
    } caster;

    caster.u32 = value;
    return caster.f;
}

static uint8_t App_FlashWaitReady(void)
{
    uint32_t guard = APP_CFG_FLASH_GUARD_MAX;

    while ((FLASH->SR & FLASH_SR_BSY) != 0U)
    {
        guard--;

        if (guard == 0U)
        {
            return 0U;
        }
    }

    return 1U;
}

static void App_FlashClearStatusFlags(void)
{
    FLASH->SR = APP_CFG_FLASH_STATUS_FLAGS;
}

static void App_FlashUnlockLocal(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U)
    {
        FLASH->KEYR = APP_CFG_FLASH_KEY1;
        FLASH->KEYR = APP_CFG_FLASH_KEY2;
    }
}

static void App_FlashLockLocal(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static uint8_t App_FlashEraseConfigSector(void)
{
    if (App_FlashWaitReady() == 0U)
    {
        return 0U;
    }

    App_FlashClearStatusFlags();
    CLEAR_BIT(FLASH->CR, FLASH_CR_PG | FLASH_CR_SER | FLASH_CR_SNB | FLASH_CR_PSIZE);
    FLASH->CR |= FLASH_PSIZE_WORD;
    FLASH->CR |= FLASH_CR_SER | (APP_CFG_FLASH_SECTOR << FLASH_CR_SNB_Pos);
    FLASH->CR |= FLASH_CR_STRT;

    if (App_FlashWaitReady() == 0U)
    {
        CLEAR_BIT(FLASH->CR, FLASH_CR_SER | FLASH_CR_SNB);
        return 0U;
    }

    CLEAR_BIT(FLASH->CR, FLASH_CR_SER | FLASH_CR_SNB);
    return 1U;
}

static uint8_t App_FlashProgramWord(uint32_t address, uint32_t data)
{
    if (App_FlashWaitReady() == 0U)
    {
        return 0U;
    }

    App_FlashClearStatusFlags();
    CLEAR_BIT(FLASH->CR, FLASH_CR_SER | FLASH_CR_SNB | FLASH_CR_PSIZE);
    FLASH->CR |= FLASH_PSIZE_WORD;
    FLASH->CR |= FLASH_CR_PG;
    *(__IO uint32_t *)address = data;

    if (App_FlashWaitReady() == 0U)
    {
        CLEAR_BIT(FLASH->CR, FLASH_CR_PG);
        return 0U;
    }

    CLEAR_BIT(FLASH->CR, FLASH_CR_PG);
    return ((*(__IO uint32_t *)address) == data) ? 1U : 0U;
}

static uint32_t App_PersistThresholdsChecksum(const AppPersistThresholds_t *cfg)
{
    return cfg->magic ^
           cfg->version ^
           cfg->alarm_temp_high_c_bits ^
           cfg->alarm_light_low_percent_bits ^
           0x5A5AA55AU;
}

static uint8_t App_IsThresholdValueValid(float temp_high_c, float light_low_percent)
{
    if ((temp_high_c < APP_ALARM_TEMP_HIGH_MIN_C) || (temp_high_c > APP_ALARM_TEMP_HIGH_MAX_C))
    {
        return 0U;
    }

    if ((light_low_percent < APP_ALARM_LIGHT_LOW_MIN_PERCENT) || (light_low_percent > APP_ALARM_LIGHT_LOW_MAX_PERCENT))
    {
        return 0U;
    }

    return 1U;
}

static uint8_t App_LoadThresholdsFromFlash(float *temp_high_c, float *light_low_percent)
{
    const AppPersistThresholds_t *cfg = (const AppPersistThresholds_t *)APP_CFG_FLASH_ADDR;
    float temp_value;
    float light_value;

    if ((temp_high_c == NULL) || (light_low_percent == NULL))
    {
        return 0U;
    }

    if ((cfg->magic != APP_CFG_FLASH_MAGIC) || (cfg->version != APP_CFG_FLASH_VERSION))
    {
        return 0U;
    }

    if (cfg->checksum != App_PersistThresholdsChecksum(cfg))
    {
        return 0U;
    }

    temp_value = App_BitsToFloat(cfg->alarm_temp_high_c_bits);
    light_value = App_BitsToFloat(cfg->alarm_light_low_percent_bits);

    if (App_IsThresholdValueValid(temp_value, light_value) == 0U)
    {
        return 0U;
    }

    *temp_high_c = temp_value;
    *light_low_percent = light_value;
    return 1U;
}

static uint8_t App_SaveThresholdsToFlash(float temp_high_c, float light_low_percent)
{
    AppPersistThresholds_t cfg;
    float saved_temp = 0.0f;
    float saved_light = 0.0f;
    uint32_t index;
    const uint32_t *word_data;
    uint8_t ok = 1U;

    if (App_IsThresholdValueValid(temp_high_c, light_low_percent) == 0U)
    {
        return 0U;
    }

    if ((App_LoadThresholdsFromFlash(&saved_temp, &saved_light) != 0U) &&
        (saved_temp == temp_high_c) &&
        (saved_light == light_low_percent))
    {
        return 1U;
    }

    cfg.magic = APP_CFG_FLASH_MAGIC;
    cfg.version = APP_CFG_FLASH_VERSION;
    cfg.alarm_temp_high_c_bits = App_FloatToBits(temp_high_c);
    cfg.alarm_light_low_percent_bits = App_FloatToBits(light_low_percent);
    cfg.checksum = App_PersistThresholdsChecksum(&cfg);
    word_data = (const uint32_t *)&cfg;

    App_FlashUnlockLocal();

    if (App_FlashEraseConfigSector() == 0U)
    {
        App_FlashLockLocal();
        return 0U;
    }

    for (index = 0U; index < APP_CFG_FLASH_WORD_COUNT; index++)
    {
        if (App_FlashProgramWord(APP_CFG_FLASH_ADDR + index * sizeof(uint32_t), word_data[index]) == 0U)
        {
            ok = 0U;
            break;
        }
    }

    App_FlashLockLocal();
    return ok;
}

static float App_ClampValue(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }

    if (value > max_value)
    {
        return max_value;
    }

    return value;
}

static void App_AdjustSelectedThresholdLocked(int8_t direction)
{
    if (direction == 0)
    {
        return;
    }

    if (g_envData.menu_item == APP_MENU_ITEM_TEMP_HIGH)
    {
        g_envData.alarm_temp_high_c = App_ClampValue(
            g_envData.alarm_temp_high_c + (float)direction * APP_ALARM_TEMP_HIGH_STEP_C,
            APP_ALARM_TEMP_HIGH_MIN_C,
            APP_ALARM_TEMP_HIGH_MAX_C);
    }
    else
    {
        g_envData.alarm_light_low_percent = App_ClampValue(
            g_envData.alarm_light_low_percent + (float)direction * APP_ALARM_LIGHT_LOW_STEP_PERCENT,
            APP_ALARM_LIGHT_LOW_MIN_PERCENT,
            APP_ALARM_LIGHT_LOW_MAX_PERCENT);
    }
}

static BaseType_t App_LockEnvData(TickType_t x_ticks_to_wait)
{
    if (g_xEnvDataMutex == NULL)
    {
        return pdFAIL;
    }

    return xSemaphoreTake(g_xEnvDataMutex, x_ticks_to_wait);
}

static void App_UnlockEnvData(void)
{
    if (g_xEnvDataMutex != NULL)
    {
        xSemaphoreGive(g_xEnvDataMutex);
    }
}

static void App_RefreshAlarmStateLocked(void)
{
    uint8_t reason = APP_ALARM_REASON_NONE;
    uint8_t light_alarm_active = (g_envData.alarm_reason & APP_ALARM_REASON_LIGHT_LOW) != 0U;
    float light_alarm_threshold = g_envData.alarm_light_low_percent;
    float light_recovery_threshold = light_alarm_threshold + APP_ALARM_LIGHT_HYSTERESIS_PERCENT;

    if ((g_envData.alarm_auto_enable != 0U) &&
        (g_envData.temperature_valid != 0U) &&
        (g_envData.temperature >= g_envData.alarm_temp_high_c))
    {
        reason |= APP_ALARM_REASON_TEMP_HIGH;
    }

    if ((g_envData.alarm_auto_enable != 0U) &&
        (g_envData.light_valid != 0U) &&
        (light_alarm_active ? (g_envData.light < light_recovery_threshold) :
                              (g_envData.light <= light_alarm_threshold)))
    {
        reason |= APP_ALARM_REASON_LIGHT_LOW;
    }

    if (g_envData.alarm_manual != 0U)
    {
        reason |= APP_ALARM_REASON_MANUAL;
    }

    if ((reason & APP_ALARM_REASON_LIGHT_LOW) != (g_envData.alarm_reason & APP_ALARM_REASON_LIGHT_LOW))
    {
        AppAlarmRecord_t *record;

        /* Reserve sequence zero for requests starting at the oldest record. */
        if (g_alarmNextSequence == UINT32_MAX)
        {
            g_alarmNextSequence = 1U;
            g_alarmHistoryCount = 0U;
        }

        record = &g_alarmHistory[(g_alarmNextSequence - 1U) % APP_ALARM_HISTORY_CAPACITY];
        record->sequence = g_alarmNextSequence++;
        record->tick = xTaskGetTickCount();
        record->light = g_envData.light;
        record->active = ((reason & APP_ALARM_REASON_LIGHT_LOW) != 0U) ? 1U : 0U;
        record->light_valid = g_envData.light_valid;

        if (g_alarmHistoryCount < APP_ALARM_HISTORY_CAPACITY)
        {
            g_alarmHistoryCount++;
        }
    }

    g_envData.alarm_reason = reason;
    g_envData.alarm_flag = (uint8_t)((reason != APP_ALARM_REASON_NONE) ? 1U : 0U);
}

BaseType_t App_EventInit(void)
{
    g_xQueueSensorToDisplay = xQueueCreate(APP_DISPLAY_QUEUE_LENGTH, sizeof(EnvData_t));
    g_xKeySem = xSemaphoreCreateBinary();
    g_xEnvDataMutex = xSemaphoreCreateMutex();

    g_envData.page = 0U;
    g_envData.temperature = -1.0f;
    g_envData.light = 0.0f;
    g_envData.temperature_valid = 0U;
    g_envData.light_valid = 0U;
    g_envData.sensor_online = 0U;
    g_envData.sensor_type = ENV_DIGITAL_SENSOR_INTERNAL_TEMP;
    g_envData.alarm_manual = 0U;
    g_envData.alarm_auto_enable = APP_ALARM_AUTO_ENABLE_DEFAULT;
    g_envData.alarm_flag = 0U;
    g_envData.alarm_reason = APP_ALARM_REASON_NONE;
    g_envData.alarm_temp_high_c = APP_ALARM_TEMP_HIGH_C;
    g_envData.alarm_light_low_percent = APP_ALARM_LIGHT_LOW_PERCENT;
    g_envData.menu_active = 0U;
    g_envData.menu_item = APP_MENU_ITEM_TEMP_HIGH;

    (void)App_LoadThresholdsFromFlash(&g_envData.alarm_temp_high_c, &g_envData.alarm_light_low_percent);

    if ((g_xQueueSensorToDisplay == NULL) ||
        (g_xKeySem == NULL) ||
        (g_xEnvDataMutex == NULL))
    {
        return pdFAIL;
    }

    return pdPASS;
}

BaseType_t App_UpdateEnvSample(const EnvSensorSample_t *sample)
{
    BaseType_t ret = pdFAIL;

    if (sample == NULL)
    {
        return pdFAIL;
    }

    if (App_LockEnvData(pdMS_TO_TICKS(20)) == pdTRUE)
    {
        g_envData.temperature = sample->temperature;
        g_envData.light = sample->light;
        g_envData.temperature_valid = sample->temperature_valid;
        g_envData.light_valid = sample->light_valid;
        g_envData.sensor_online = sample->digital_sensor_online;
        g_envData.sensor_type = sample->digital_sensor_type;
        g_envData.tick = xTaskGetTickCount();
        App_RefreshAlarmStateLocked();
        App_UnlockEnvData();
        ret = pdPASS;
    }

    return ret;
}

BaseType_t App_ApplyKeyEvent(KeyEvent_t key_event)
{
    BaseType_t ret = pdFAIL;

    if (App_LockEnvData(pdMS_TO_TICKS(20)) == pdTRUE)
    {
        switch (key_event)
        {
            case KEY_EVENT_KEY0_PRESS:
                if ((g_envData.page == APP_DISPLAY_PAGE_CONFIG) && (g_envData.menu_active != 0U))
                {
                    App_AdjustSelectedThresholdLocked(-1);
                }
                else
                {
                    g_envData.page = (uint8_t)((g_envData.page + 1U) % APP_DISPLAY_PAGE_COUNT);
                }
                break;

            case KEY_EVENT_KEY1_PRESS:
                if (g_envData.page == APP_DISPLAY_PAGE_CONFIG)
                {
                    if (g_envData.menu_active == 0U)
                    {
                        g_envData.menu_active = 1U;
                        g_envData.menu_item = APP_MENU_ITEM_TEMP_HIGH;
                    }
                    else
                    {
                        g_envData.menu_item = (AppMenuItem_t)((g_envData.menu_item + 1U) % APP_MENU_ITEM_COUNT);
                    }
                }
                else
                {
                    g_envData.alarm_manual = (uint8_t)(g_envData.alarm_manual ? 0U : 1U);
                }
                break;

            case KEY_EVENT_KEY2_PRESS:
                if ((g_envData.page == APP_DISPLAY_PAGE_CONFIG) && (g_envData.menu_active != 0U))
                {
                    App_AdjustSelectedThresholdLocked(1);
                }
                else
                {
                    g_envData.alarm_auto_enable = (uint8_t)(g_envData.alarm_auto_enable ? 0U : 1U);
                }
                break;

            case KEY_EVENT_WKUP_PRESS:
                if ((g_envData.page == APP_DISPLAY_PAGE_CONFIG) && (g_envData.menu_active != 0U))
                {
                    (void)App_SaveThresholdsToFlash(g_envData.alarm_temp_high_c,
                                                    g_envData.alarm_light_low_percent);
                    g_envData.menu_active = 0U;
                    g_envData.page = 0U;
                }
                else
                {
                    g_envData.page = 0U;
                    g_envData.alarm_manual = 0U;
                    g_envData.alarm_auto_enable = APP_ALARM_AUTO_ENABLE_DEFAULT;
                }
                break;

            default:
                break;
        }

        App_RefreshAlarmStateLocked();
        App_UnlockEnvData();
        ret = pdPASS;
    }

    return ret;
}

BaseType_t App_GetEnvData(EnvData_t *out_data, TickType_t x_ticks_to_wait)
{
    BaseType_t ret = pdFAIL;

    if (out_data == NULL)
    {
        return pdFAIL;
    }

    if (App_LockEnvData(x_ticks_to_wait) == pdTRUE)
    {
        *out_data = g_envData;
        App_UnlockEnvData();
        ret = pdPASS;
    }

    return ret;
}

BaseType_t App_PublishLatestEnvData(void)
{
    EnvData_t data;

    if ((g_xQueueSensorToDisplay == NULL) ||
        (App_GetEnvData(&data, pdMS_TO_TICKS(20)) != pdPASS))
    {
        return pdFAIL;
    }

    return xQueueOverwrite(g_xQueueSensorToDisplay, &data);
}

BaseType_t App_SetLightThreshold(uint32_t percent)
{
    if ((percent < (uint32_t)APP_ALARM_LIGHT_LOW_MIN_PERCENT) ||
        (percent > (uint32_t)APP_ALARM_LIGHT_LOW_MAX_PERCENT) ||
        (App_LockEnvData(pdMS_TO_TICKS(20)) != pdTRUE))
    {
        return pdFAIL;
    }

    g_envData.alarm_light_low_percent = (float)percent;
    App_RefreshAlarmStateLocked();
    App_UnlockEnvData();
    (void)App_PublishLatestEnvData();
    return pdPASS;
}

BaseType_t App_GetAlarmHistory(uint32_t from_sequence, AppAlarmHistoryPage_t *page)
{
    if ((page == NULL) || (App_LockEnvData(pdMS_TO_TICKS(20)) != pdTRUE))
    {
        return pdFAIL;
    }

    page->count = 0U;
    page->oldest_sequence = g_alarmNextSequence - g_alarmHistoryCount;
    page->next_sequence = g_alarmNextSequence;
    if (from_sequence == 0U)
    {
        from_sequence = page->oldest_sequence;
    }

    if (from_sequence >= page->oldest_sequence)
    {
        while ((from_sequence < g_alarmNextSequence) && (page->count < APP_ALARM_HISTORY_PAGE_SIZE))
        {
            page->records[page->count++] = g_alarmHistory[(from_sequence - 1U) % APP_ALARM_HISTORY_CAPACITY];
            from_sequence++;
        }

        if (page->count != 0U)
        {
            page->next_sequence = from_sequence;
        }
    }

    App_UnlockEnvData();
    return pdPASS;
}
