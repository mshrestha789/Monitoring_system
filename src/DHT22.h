/* 

	DHT22 temperature sensor driver

*/

#ifndef DHT22_H_  
#define DHT22_H_

#define DHT_OK 0
#define DHT_CHECKSUM_ERROR -1
#define DHT_TIMEOUT_ERROR -2

#define DHT22_DEBUG 0

typedef struct{
    int dht_pin;
    float dht_humidity;
	float dht_temperature;
} dht22_info_t;




// == function prototypes =======================================

void 	errorHandler(int response);
int 	read_dht22(dht22_info_t *dh);

#endif