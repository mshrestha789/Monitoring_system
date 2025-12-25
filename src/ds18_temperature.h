#ifndef DS18_TEMPERATURE_H  
#define DS18_TEMPERATURE_H_


#define ONEWIRE_MAX_DS18B20 6

#define DS18_DEBUG 0



void init_ds18_temperature(int sensor_gpio);
void read_ds18_temperature(float *temperature, int *number_of_sensor);

#endif
