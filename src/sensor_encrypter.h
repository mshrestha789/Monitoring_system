#ifndef SENSOR_ENCRYPTER_H
#define SENSOR_ENCRYPTER_H

#include <stdint.h> 

#define SENSOR_ENC_LOG		0
void encrypt_cbc(uint8_t* input, uint8_t* output, uint32_t* output_length, uint32_t max_output_size);

#endif 
