#include "./BSP/ADC/adc3.h"

#define ADC_TEMP_AVERAGE_TIMES              16U
#define ADC_TEMP_V25                        0.76f
#define ADC_TEMP_AVG_SLOPE                  0.0025f
#define ADC_TEMP_VREF                       3.3f
#define ADC_TEMP_RESOLUTION                 4096.0f

static ADC_HandleTypeDef g_hadc3;
static ADC_HandleTypeDef g_hadc1_temp;
static uint8_t g_adc3_ready = 0U;
static uint8_t g_adc1_temp_ready = 0U;

static void adc_common_single_init(ADC_HandleTypeDef *hadc, ADC_TypeDef *instance)
{
    hadc->Instance = instance;
    hadc->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc->Init.Resolution = ADC_RESOLUTION_12B;
    hadc->Init.ScanConvMode = DISABLE;
    hadc->Init.ContinuousConvMode = DISABLE;
    hadc->Init.DiscontinuousConvMode = DISABLE;
    hadc->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc->Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc->Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc->Init.NbrOfConversion = 1;
    hadc->Init.DMAContinuousRequests = DISABLE;
    hadc->Init.EOCSelection = ADC_EOC_SINGLE_CONV;
}

void adc3_init(void)
{
    if (g_adc3_ready != 0U)
    {
        return;
    }

    adc_common_single_init(&g_hadc3, ADC3);

    __HAL_RCC_ADC3_CLK_ENABLE();

    if (HAL_ADC_Init(&g_hadc3) == HAL_OK)
    {
        g_adc3_ready = 1U;
    }
}

uint16_t adc3_get_chx_result(uint32_t ch)
{
    ADC_ChannelConfTypeDef adc_ch_conf = {0};
    uint16_t adc_value = 0U;

    if (g_adc3_ready == 0U)
    {
        adc3_init();
    }

    adc_ch_conf.Channel = ch;
    adc_ch_conf.Rank = 1;
    adc_ch_conf.SamplingTime = ADC_SAMPLETIME_480CYCLES;

    if (HAL_ADC_ConfigChannel(&g_hadc3, &adc_ch_conf) != HAL_OK)
    {
        return 0U;
    }

    if (HAL_ADC_Start(&g_hadc3) != HAL_OK)
    {
        return 0U;
    }

    if (HAL_ADC_PollForConversion(&g_hadc3, 10U) == HAL_OK)
    {
        adc_value = (uint16_t)HAL_ADC_GetValue(&g_hadc3);
    }

    (void)HAL_ADC_Stop(&g_hadc3);

    return adc_value;
}

uint16_t adc3_get_result_average(uint32_t ch, uint8_t times)
{
    uint32_t temp_val = 0U;
    uint8_t i;

    if (times == 0U)
    {
        return 0U;
    }

    for (i = 0; i < times; i++)
    {
        temp_val += adc3_get_chx_result(ch);
    }

    return (uint16_t)(temp_val / times);
}

uint8_t adc_temp_init(void)
{
    if (g_adc1_temp_ready != 0U)
    {
        return 0U;
    }

    adc_common_single_init(&g_hadc1_temp, ADC1);

    __HAL_RCC_ADC1_CLK_ENABLE();

    if (HAL_ADC_Init(&g_hadc1_temp) != HAL_OK)
    {
        return 1U;
    }

    g_adc1_temp_ready = 1U;
    return 0U;
}

uint8_t adc_temp_get_temperature_x10(short *temperature_x10)
{
    ADC_ChannelConfTypeDef adc_ch_conf = {0};
    uint32_t adc_sum = 0U;
    uint32_t adc_avg;
    float voltage;
    float temperature;
    uint8_t i;

    if (temperature_x10 == NULL)
    {
        return 1U;
    }

    if ((g_adc1_temp_ready == 0U) && (adc_temp_init() != 0U))
    {
        return 1U;
    }

    adc_ch_conf.Channel = ADC_CHANNEL_TEMPSENSOR;
    adc_ch_conf.Rank = 1;
    adc_ch_conf.SamplingTime = ADC_SAMPLETIME_480CYCLES;

    if (HAL_ADC_ConfigChannel(&g_hadc1_temp, &adc_ch_conf) != HAL_OK)
    {
        return 1U;
    }

    for (i = 0; i < ADC_TEMP_AVERAGE_TIMES; i++)
    {
        if (HAL_ADC_Start(&g_hadc1_temp) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&g_hadc1_temp);
            return 1U;
        }

        if (HAL_ADC_PollForConversion(&g_hadc1_temp, 10U) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&g_hadc1_temp);
            return 1U;
        }

        adc_sum += HAL_ADC_GetValue(&g_hadc1_temp);
        (void)HAL_ADC_Stop(&g_hadc1_temp);
    }

    adc_avg = adc_sum / ADC_TEMP_AVERAGE_TIMES;
    voltage = ((float)adc_avg * ADC_TEMP_VREF) / ADC_TEMP_RESOLUTION;
    temperature = ((voltage - ADC_TEMP_V25) / ADC_TEMP_AVG_SLOPE) + 25.0f;

    *temperature_x10 = (short)(temperature * 10.0f);
    return 0U;
}
