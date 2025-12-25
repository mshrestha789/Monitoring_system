#include "adc_moisture.h"
#include "driver/adc.h"


void init_adc_moisture(adc1_channel_t *adc1_channels, int adc1_count, adc2_channel_t *adc2_channels, int adc2_count)
{
    if (adc1_channels != NULL && adc1_count > 0) 
	{
        for (int i = 0; i < adc1_count; i++) {
            adc1_config_channel_atten(adc1_channels[i], ADC_ATTEN_DB_11);
        }
    }
    if (adc2_channels != NULL && adc2_count > 0) 
	{
        for (int i = 0; i < adc2_count; i++) 
		{
            adc2_config_channel_atten(adc2_channels[i], ADC_ATTEN_DB_11);
        }
    }
}

void read_adc_moisture(adc1_channel_t *adc1_channels, int adc1_count, adc2_channel_t *adc2_channels, int adc2_count, float *moisture_val)
{
    int adc_reading;
    esp_err_t adc2_err;

    
    if (adc1_channels != NULL && adc1_count > 0) 
	{
        for (int i = 0; i < adc1_count; i++) 
		{
            adc_reading = adc1_get_raw(adc1_channels[i]);
            moisture_val[i] = (adc_reading * 3.3) / 4095;
        }
    }

    // Check and read from ADC2 channels
    if (adc2_channels != NULL && adc2_count > 0) 
	{
        for (int i = 0; i < adc2_count; i++) 
		{
            adc2_err = adc2_get_raw(adc2_channels[i], ADC_WIDTH_BIT_12, &adc_reading);
            if (adc2_err == ESP_OK) 
			{
                moisture_val[adc1_count + i] = (adc_reading * 3.3) / 4095;
            } 
			else 
			{
                moisture_val[adc1_count + i] = -1; // Indicate an error
            }
        }
    }
}

#if 0
void init_adc_moisture(void)
{
	adc1_config_channel_atten(ADC1_CHANNEL_9, ADC_ATTEN_DB_11);
	adc2_config_channel_atten(ADC2_CHANNEL_0, ADC_ATTEN_DB_11);
	adc2_config_channel_atten(ADC2_CHANNEL_1, ADC_ATTEN_DB_11);
	adc2_config_channel_atten(ADC2_CHANNEL_2, ADC_ATTEN_DB_11);
	adc2_config_channel_atten(ADC2_CHANNEL_3, ADC_ATTEN_DB_11);	
}

void read_adc_moisture(float *moisture_val)
{
	int adc_reading;
	adc2_get_raw(ADC2_CHANNEL_0, ADC_WIDTH_BIT_12, &adc_reading);
	moisture_val[0] = (adc_reading * 3.3)/4093;
	adc2_get_raw(ADC2_CHANNEL_1, ADC_WIDTH_BIT_12, &adc_reading);
	moisture_val[1] = (adc_reading * 3.3)/4093;
	adc2_get_raw(ADC2_CHANNEL_2, ADC_WIDTH_BIT_12, &adc_reading);
	moisture_val[2] = (adc_reading * 3.3)/4093;
	adc2_get_raw(ADC2_CHANNEL_3, ADC_WIDTH_BIT_12, &adc_reading);
	moisture_val[3] = (adc_reading * 3.3)/4093;	
	adc_reading = adc1_get_raw(ADC1_CHANNEL_9);
	moisture_val[4] = (adc_reading * 3.3)/4093;	
}
#endif


#if 0
int main() {
    // Specify the ADC channels you want to use, set NULL for unused ADCs
    adc1_channel_t adc1_channels[] = {ADC1_CHANNEL_6}; // Example for ADC1
    int adc1_count = sizeof(adc1_channels) / sizeof(adc1_channels[0]);

    adc2_channel_t *adc2_channels = NULL; // Assuming no ADC2 channels are used
    int adc2_count = 0; // Set to 0 to indicate no ADC2 channels used

    // Initialize ADC channels
    init_adc_moisture_adc(adc1_channels, adc1_count, adc2_channels, adc2_count);

    // Allocate memory for moisture values based on the total count of used channels
    float moisture_val[adc1_count + adc2_count]; // Size dynamically adjusted

    // Read moisture values
    read_adc_moisture(adc1_channels, adc1_count, adc2_channels, adc2_count, moisture_val);

    // Process and print moisture values
    for (int i = 0; i < (adc1_count + adc2_count); i++) {
        printf("Moisture Channel %d: %.2f\n", i + 1, moisture_val[i]);
    }

    return 0;
}
#endif

