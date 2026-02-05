#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f1xx_hal.h"

typedef struct
{
    GPIO_TypeDef *PORT;
    uint16_t PIN;
    TIM_HandleTypeDef *htim;

    uint8_t Humi_Int;
    uint8_t Humi_Dec;
    uint8_t Temp_Int;
    uint8_t Temp_Dec;
    uint8_t Checksum;

    float Temp;
    float Humi;

} DHT11_t;

void DHT11_Init(DHT11_t *dht,
                GPIO_TypeDef *port,
                uint16_t pin,
                TIM_HandleTypeDef *htim);

uint8_t DHT11_Read(DHT11_t *dht);   // 1 = OK, 0 = ERROR

#endif
