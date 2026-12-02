#include "./BSP/ENV/env_monitor.h"
#include "./BSP/ADC/adc3.h"
#include "./BSP/LSENS/lsens.h"

#define ENV_INTERNAL_TEMP_SAMPLE_INTERVAL_MS    1000U
#define ENV_INTERNAL_TEMP_OFFLINE_FAIL_LIMIT    2U

static uint8_t g_internal_temp_ready = 0U;
static uint8_t g_internal_temp_valid = 0U;
static uint8_t g_internal_temp_fail_count = 0U;
static uint8_t g_digital_sensor_online = 0U;
static uint32_t g_last_internal_temp_tick = 0U;
static float g_last_temperature = -1.0f;

static void env_internal_temp_mark_fail(void)
{
    if (g_internal_temp_fail_count < 0xFFU)
    {
        g_internal_temp_fail_count++;
    }

    if (g_internal_temp_fail_count >= ENV_INTERNAL_TEMP_OFFLINE_FAIL_LIMIT)
    {
        g_internal_temp_ready = 0U;
        g_internal_temp_valid = 0U;
        g_digital_sensor_online = 0U;
        g_last_temperature = -1.0f;
    }
}

static void env_init_internal_temp_if_needed(void)
{
    if ((g_internal_temp_ready == 0U) && (adc_temp_init() == 0U))
    {
        g_internal_temp_ready = 1U;
        g_internal_temp_fail_count = 0U;
        g_digital_sensor_online = 1U;
    }
}

static void env_sample_internal_temp(uint32_t now_tick)
{
    short temperature_x10 = 0;

    if ((g_last_internal_temp_tick != 0U) &&
        ((now_tick - g_last_internal_temp_tick) < ENV_INTERNAL_TEMP_SAMPLE_INTERVAL_MS))
    {
        return;
    }

    g_last_internal_temp_tick = now_tick;
    env_init_internal_temp_if_needed();

    if ((g_internal_temp_ready != 0U) && (adc_temp_get_temperature_x10(&temperature_x10) == 0U))
    {
        g_last_temperature = (float)temperature_x10 / 10.0f;
        g_internal_temp_valid = 1U;
        g_internal_temp_fail_count = 0U;
        g_digital_sensor_online = 1U;
    }
    else
    {
        env_internal_temp_mark_fail();
    }
}

void env_bsp_init(void)
{
    lsens_init();

    g_internal_temp_ready = 0U;
    g_internal_temp_valid = 0U;
    g_internal_temp_fail_count = 0U;
    g_digital_sensor_online = 0U;
    g_last_internal_temp_tick = 0U;
    g_last_temperature = -1.0f;

    env_init_internal_temp_if_needed();
}

uint8_t env_bsp_sample(EnvSensorSample_t *sample)
{
    uint32_t now_tick;

    if (sample == NULL)
    {
        return 0U;
    }

    now_tick = HAL_GetTick();
    env_sample_internal_temp(now_tick);

    sample->temperature = g_last_temperature;
    sample->light = (float)lsens_get_val();
    sample->temperature_valid = g_internal_temp_valid;
    sample->light_valid = 1U;
    sample->digital_sensor_online = g_digital_sensor_online;
    sample->digital_sensor_type = ENV_DIGITAL_SENSOR_INTERNAL_TEMP;

    return 1U;
}

const char *env_bsp_get_sensor_name(EnvDigitalSensorType_t sensor_type)
{
    (void)sensor_type;
    return "MCU_TEMP";
}
