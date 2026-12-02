#ifndef __ADC3_H
#define __ADC3_H

#include "./SYSTEM/sys/sys.h"

void adc3_init(void);
uint16_t adc3_get_chx_result(uint32_t ch);
uint16_t adc3_get_result_average(uint32_t ch, uint8_t times);
uint8_t adc_temp_init(void);
uint8_t adc_temp_get_temperature_x10(short *temperature_x10);

#endif
