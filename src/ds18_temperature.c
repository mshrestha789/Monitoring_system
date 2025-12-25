#include "ds18_temperature.h"
#include "onewire_bus.h"
#include "ds18b20.h"

#include "esp_log.h"
#include "esp_check.h"

//#define ONEWIRE_BUS_GPIO    19

#if DS18_DEBUG == 1
#define DSI8_LOG(fmt, ...) ESP_LOGI("DS18_Temperature", fmt, ##__VA_ARGS__)
#else
#define DSI8_LOG(fmt, ...)
#endif



ds18b20_device_handle_t g_ds18b20s[ONEWIRE_MAX_DS18B20];
int g_ds18b20_device_num = 0;
//static const char *TAG = "DS18_Temperature";

void read_ds18_temperature(float *temperature, int *number_of_sensor)
{
    esp_err_t err_chk;
    for (int i = 0; i < g_ds18b20_device_num; i ++) 
	{
        ds18b20_trigger_temperature_conversion(g_ds18b20s[i]);
		err_chk = ds18b20_get_temperature(g_ds18b20s[i], &temperature[i]);
		if(err_chk != ESP_OK)
		{
			temperature[i] = 0;
		}       
    }
	*number_of_sensor = g_ds18b20_device_num;
	
}


void init_ds18_temperature(int sensor_gpio)
{
	onewire_bus_handle_t bus;
    onewire_bus_config_t bus_config = 
	{
        .bus_gpio_num = sensor_gpio,
    };
    onewire_bus_rmt_config_t rmt_config = 
	{
        .max_rx_bytes = 10, // 1byte ROM command + 8byte ROM number + 1byte device command
    };
    ESP_ERROR_CHECK(onewire_new_bus_rmt(&bus_config, &rmt_config, &bus));
    DSI8_LOG("1-Wire bus installed on GPIO%d", sensor_gpio);
	
	
    
    onewire_device_iter_handle_t iter = NULL;
    onewire_device_t next_onewire_device;
    esp_err_t search_result = ESP_OK;
	
	ESP_ERROR_CHECK(onewire_new_device_iter(bus, &iter));
    DSI8_LOG("Device iterator created, start searching...");

    // create 1-wire device iterator, which is used for device search
    ESP_ERROR_CHECK(onewire_new_device_iter(bus, &iter));
    
    do 
	{
        search_result = onewire_device_iter_get_next(iter, &next_onewire_device);
        if (search_result == ESP_OK) 
		{ // found a new device, let's check if we can upgrade it to a DS18B20
            ds18b20_config_t ds_cfg = {};
            if (ds18b20_new_device(&next_onewire_device, &ds_cfg, &g_ds18b20s[g_ds18b20_device_num]) == ESP_OK) 
			{
                DSI8_LOG("Found a DS18B20[%d], address: %016llX", g_ds18b20_device_num, next_onewire_device.address);
                g_ds18b20_device_num++;
                if (g_ds18b20_device_num >= ONEWIRE_MAX_DS18B20) 
				{
                    DSI8_LOG("Max DS18B20 number reached, stop searching...");
                    break;
                }
            } 
			else 
			{
                DSI8_LOG("Found an unknown device, address: %016llX", next_onewire_device.address);
            }
        }
    } while (search_result != ESP_ERR_NOT_FOUND);
    ESP_ERROR_CHECK(onewire_del_device_iter(iter));
    DSI8_LOG("Searching done, %d DS18B20 device(s) found", g_ds18b20_device_num);

    // set resolution for all DS18B20s
    for (int i = 0; i < g_ds18b20_device_num; i++) 
	{
        // set resolution
        ESP_ERROR_CHECK(ds18b20_set_resolution(g_ds18b20s[i], DS18B20_RESOLUTION_12B));
    }
}
