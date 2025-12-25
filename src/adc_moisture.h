#ifndef ADC_MOISTURE_H  
#define ADC_MOISTURE_H_

#include "driver/adc.h"
// == function prototypes =======================================

void init_adc_moisture(adc1_channel_t *adc1_channels, int adc1_count, adc2_channel_t *adc2_channels, int adc2_count);
void read_adc_moisture(adc1_channel_t *adc1_channels, int adc1_count, adc2_channel_t *adc2_channels, int adc2_count, float *moisture_val);

#endif
