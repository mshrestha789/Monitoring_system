#include "sensor_manager.h"
#include <stdio.h>
#include <time.h>
#include "sntp_interface.h"
#include "adc_moisture.h"
#include "ds18_temperature.h"
#include "DHT22.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


#if SENSOR_MNG_DEBUG == 1
#define SENSOR_MNG_LOG(fmt, ...) printf(fmt, ##__VA_ARGS__)
#else
#define SENSOR_MNG_LOG(fmt, ...)
#endif


static adc1_channel_t g_adc1_channels[] = {ADC1_CHANNEL_9, ADC1_CHANNEL_8}; 
static int g_adc1_count = sizeof(g_adc1_channels) / sizeof(g_adc1_channels[0]);

static adc2_channel_t g_adc2_channels[] = {ADC2_CHANNEL_0, ADC2_CHANNEL_1, ADC2_CHANNEL_2, ADC2_CHANNEL_3}; 
static int g_adc2_count = sizeof(g_adc2_channels) / sizeof(g_adc2_channels[0]);

#define DS18_GPIO		19

void init_sensors(void)
{
    init_adc_moisture(g_adc1_channels, g_adc1_count, g_adc2_channels, g_adc2_count);
	init_ds18_temperature(DS18_GPIO);
	
}

/* usage example
char *d = NULL;
    int l = 0;
    
    create_sensor_telemetry(&d, &l);
*/

void create_sensor_telemetry(char *origin, char *module, char *version, char **data, uint32_t *telemetry_len) 
{  
    static char buff[MAX_TELEMETRY_BUFF];
    //dht22_info_t dht22_data[SENSOR_NUMBERS] = {{4}, {5}, {6}, {7}, {15}};
	dht22_info_t dht22_data[] = {
        {4, 0, 0}, // Initialize each struct with a pin number
        {5, 0, 0},
        {6, 0, 0},
        {7, 0, 0},
        {15, 0, 0},
		{16, 0, 0}
    };
	
	//dht22_info_t dht22_data[SENSOR_NUMBERS];
    int i, j;
    for(i = 0; i < SENSOR_NUMBERS; ++i) 
	{
        
		uint32_t retry_count = 0;
		bool read_success = false;
		float humidity_sum = 0, temperature_sum = 0;
		int successful_reads = 0;
		
		for(j = 0; j < 10; j++)
		{

			retry_count = 0; // Reset retry count for each of the three readings
			read_success = false; // Reset read success for each reading
			// Loop until data is successfully read or retry limit is reached
			while (!read_success && retry_count <= 3) 
			{
				if (read_dht22(&dht22_data[i]) != DHT_OK) 
				{
					SENSOR_MNG_LOG("DH2 Error");
					dht22_data[i].dht_humidity = dht22_data[i].dht_temperature = -1;
					retry_count++;
					if (retry_count <= 3) 
					{
						vTaskDelay(2000 / portTICK_PERIOD_MS);
					}
				}	 
				else 
				{
					// Reading succeeded
					humidity_sum += dht22_data[i].dht_humidity;
					temperature_sum += dht22_data[i].dht_temperature;
					successful_reads++;
					read_success = true;
				}
			}
			vTaskDelay(10/portTICK_PERIOD_MS);
		}
		if (successful_reads > 0) // Only average if we have successful reads
		{
			dht22_data[i].dht_humidity = humidity_sum / successful_reads;
			dht22_data[i].dht_temperature = temperature_sum / successful_reads;
		}
		else
		{
			dht22_data[i].dht_humidity = dht22_data[i].dht_temperature = -1;
		}
	}
	
	//float ds_temperature[SENSOR_NUMBERS] = {-1, -1, -1, -1, -1}; // Initialize with default error values
	float ds_temperature[] = {-1, -1, -1, -1, -1, -1}; // Initialize with default error values
    int number_of_sensor = 0;
	float temp_sum[SENSOR_NUMBERS] = {0};
    for(i = 0; i < 10; i++)
	{
		number_of_sensor = 0;
		read_ds18_temperature(ds_temperature, &number_of_sensor);
		for(j = 0; j < number_of_sensor; j++)
		{
			temp_sum[j] += ds_temperature[j];
		}
		vTaskDelay(10/portTICK_PERIOD_MS);
	}
    for(j = 0; j < number_of_sensor; j++)
	{
		ds_temperature[j] = temp_sum[j] / 10;
		temp_sum[j] = 0;
	}
    
	float moisture_val[SENSOR_NUMBERS];
	for(i = 0; i < 10; i++)
	{
		read_adc_moisture(g_adc1_channels, g_adc1_count, g_adc2_channels, g_adc2_count, moisture_val);
		for(j = 0; j < SENSOR_NUMBERS; j++)
		{
			temp_sum[j] += moisture_val[j];
		}
		vTaskDelay(10/portTICK_PERIOD_MS);
	}
	for(j = 0; j < SENSOR_NUMBERS; j++)
	{
		moisture_val[j] = temp_sum[j] / 10;
	}

	sntp_interface_get_current_time();
	time_t now;
    struct tm timeinfo;
    char date_buf[64], time_buf[64]; // Buffers for date and time
    time(&now);
    localtime_r(&now, &timeinfo); // Convert to local time
    
    strftime(date_buf, sizeof(date_buf), "%x", &timeinfo);

    strftime(time_buf, sizeof(time_buf), "%X", &timeinfo);
    SENSOR_MNG_LOG("\nThe current time is: %s", time_buf);
	
    int written = snprintf(buff, sizeof(buff), 
					"{\"Org\":\"%s\",\"Mdl\":\"%s\",\"Ver\":\"%s\",\"Date\":\"%s\",\"Time\":\"%s\","
                    "\"DT1\": %.2f, \"DT2\": %.2f, \"DT3\": %.2f, \"DT4\": %.2f, "
					"\"DT5\": %.2f, \"DT6\": %.2f, \"DH1\": %.2f, \"DH2\": %.2f, "
					"\"DH3\": %.2f, \"DH4\": %.2f, \"DH5\": %.2f, \"DH6\": %.2f, "
					"\"ST1\": %.2f, \"ST2\": %.2f, \"ST3\": %.2f, \"ST4\": %.2f, "
					"\"ST5\": %.2f, \"ST6\": %.2f, \"M1\": %.2f, \"M2\": %.2f, \"M3\": %.2f, "
					"\"M4\": %.2f, \"M5\": %.2f, \"M6\": %.2f}",
					origin, module, version, date_buf, time_buf,
                    dht22_data[0].dht_temperature, dht22_data[1].dht_temperature, dht22_data[2].dht_temperature,
                    dht22_data[3].dht_temperature, dht22_data[4].dht_temperature, dht22_data[5].dht_temperature,
                    dht22_data[0].dht_humidity, dht22_data[1].dht_humidity, dht22_data[2].dht_humidity,
                    dht22_data[3].dht_humidity, dht22_data[4].dht_humidity, dht22_data[5].dht_humidity,
                    ds_temperature[0], ds_temperature[1], ds_temperature[2],
                    ds_temperature[3], ds_temperature[4], ds_temperature[5],
                    moisture_val[0], moisture_val[1], moisture_val[2], moisture_val[3], moisture_val[4], moisture_val[5]);

    if (written > 0) 
	{
        *data = buff;
        *telemetry_len = (uint32_t)written;
    } 
	else 
	{
        *data = NULL;
        *telemetry_len = 0;
    }
}


#if 0
void create_sensor_telemetry(char **data, uint32_t *data_len) {
    
    static char buff[400];
    dht22_info_t dht22_data[SENSOR_NUMBERS] = {
        {4, 0, 0}, // Initialize each struct with a pin number
        {5, 0, 0},
        {6, 0, 0},
        {7, 0, 0},
        {8, 0, 0}
    };

    for(int i = 0; i < SENSOR_NUMBERS; i++) {
        int ret = read_dht22(&dht22_data[i]);
        if(ret != 0) { // Assuming DHT_OK is defined as 0
            dht22_data[i].dht_humidity = -100;
            dht22_data[i].dht_temperature = -100;
        }
    }

    float ds_temperature[SENSOR_NUMBERS];
    int number_of_sensor = 0; // Initialize to zero
    read_ds18_temperature(ds_temperature, &number_of_sensor);
    for(int i = 0; i < SENSOR_NUMBERS; i++) {
        if(i >= number_of_sensor) { // Corrected logic
            ds_temperature[i] = -100;
        }
    }

    float moisture[SENSOR_NUMBERS];
    read_adc_moisture(moisture);

    int written = snprintf(buff, sizeof(buff), 
                    "DHT_TEMPERATURE1: %.2f, DHT_TEMPERATURE2: %.2f, DHT_TEMPERATURE3: %.2f, "
                    "DHT_TEMPERATURE4: %.2f, DHT_TEMPERATURE5: %.2f, DHT_HUMIDITY1: %.2f, "
                    "DHT_HUMIDITY2: %.2f, DHT_HUMIDITY3: %.2f, DHT_HUMIDITY4: %.2f, "
                    "DHT_HUMIDITY5: %.2f, DS_TEMPERATURE1: %.2f, DS_TEMPERATURE2: %.2f, "
                    "DS_TEMPERATURE3: %.2f, DS_TEMPERATURE4: %.2f, DS_TEMPERATURE5: %.2f, "
                    "MOISTURE1: %.2f, MOISTURE2: %.2f, MOISTURE3: %.2f, MOISTURE4: %.2f, "
                    "MOISTURE5: %.2f",
                    dht22_data[0].dht_temperature, dht22_data[1].dht_temperature, dht22_data[2].dht_temperature,
                    dht22_data[3].dht_temperature, dht22_data[4].dht_temperature,
                    dht22_data[0].dht_humidity, dht22_data[1].dht_humidity, dht22_data[2].dht_humidity,
                    dht22_data[3].dht_humidity, dht22_data[4].dht_humidity,
                    ds_temperature[0], ds_temperature[1], ds_temperature[2],
                    ds_temperature[3], ds_temperature[4],
                    moisture[0], moisture[1], moisture[2], moisture[3], moisture[4]);

    if (written > 0) {
        *data = buff; // Point to the static buffer
        *data_len = (uint32_t)written; // Assign the length of the written string
    } else {
        // Handle snprintf error
        *data = NULL;
        *data_len = 0;
    }
}
#endif
