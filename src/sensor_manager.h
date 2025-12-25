#ifndef _SRC_SENSOR_MANAGER_H
#define _SRC_SENSOR_MANAGER_H

#include <stdint.h> 


#define SENSOR_MNG_DEBUG		0
#define SENSOR_NUMBERS 			6
#define MAX_TELEMETRY_BUFF		500
// Initialize all sensors used in the system
void init_sensors(void);

// Create a telemetry string from all sensor readings
// The function updates a pointer to a string buffer and its length
void create_sensor_telemetry(char *origin, char *module, char *version, char **data, uint32_t *telemetry_len);

#endif 
