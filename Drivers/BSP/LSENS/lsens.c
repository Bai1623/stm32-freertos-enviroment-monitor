#include "./BSP/ADC/adc3.h"
#include "./BSP/LSENS/lsens.h"

void lsens_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;

    LSENS_ADC3_CHX_GPIO_CLK_ENABLE();

    gpio_init_struct.Pin = LSENS_ADC3_CHX_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_ANALOG;
    gpio_init_struct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(LSENS_ADC3_CHX_GPIO_PORT, &gpio_init_struct);

    adc3_init();
}

uint8_t lsens_get_val(void)
{
    uint32_t temp_val;

    temp_val = adc3_get_result_average(LSENS_ADC3_CHX, 10);
    temp_val /= 40U;

    if (temp_val > 100U)
    {
        temp_val = 100U;
    }

    return (uint8_t)(100U - temp_val);
}
