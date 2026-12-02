#ifndef __LSENS_H
#define __LSENS_H

#include "./SYSTEM/sys/sys.h"

#define LSENS_ADC3_CHX_GPIO_PORT            GPIOF
#define LSENS_ADC3_CHX_GPIO_PIN             GPIO_PIN_7
#define LSENS_ADC3_CHX_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOF_CLK_ENABLE(); }while(0)

#define LSENS_ADC3_CHX                      ADC_CHANNEL_5

void lsens_init(void);
uint8_t lsens_get_val(void);

#endif
