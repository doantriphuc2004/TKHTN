#include "dht11.h"

/* ================= PRIVATE ================= */

static void DHT11_SetOutput(DHT11_t *dht)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = dht->PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(dht->PORT, &GPIO_InitStruct);
}

static void DHT11_SetInput(DHT11_t *dht)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin  = dht->PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(dht->PORT, &GPIO_InitStruct);
}

static void DHT11_DelayUs(DHT11_t *dht, uint16_t us)
{
    __HAL_TIM_SET_COUNTER(dht->htim, 0);
    while (__HAL_TIM_GET_COUNTER(dht->htim) < us);
}

static uint8_t DHT11_ReadByte(DHT11_t *dht)
{
    uint8_t i, data = 0;

    for (i = 0; i < 8; i++)
    {
        while (!HAL_GPIO_ReadPin(dht->PORT, dht->PIN));
        DHT11_DelayUs(dht, 40);

        if (HAL_GPIO_ReadPin(dht->PORT, dht->PIN))
            data |= (1 << (7 - i));

        while (HAL_GPIO_ReadPin(dht->PORT, dht->PIN));
    }
    return data;
}

/* ================= PUBLIC ================= */

void DHT11_Init(DHT11_t *dht,
                GPIO_TypeDef *port,
                uint16_t pin,
                TIM_HandleTypeDef *htim)
{
    dht->PORT = port;
    dht->PIN  = pin;
    dht->htim = htim;
}

uint8_t DHT11_Read(DHT11_t *dht)
{
    uint8_t sum;

    /* Start signal */
    DHT11_SetOutput(dht);
    HAL_GPIO_WritePin(dht->PORT, dht->PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(dht->PORT, dht->PIN, GPIO_PIN_SET);
    DHT11_DelayUs(dht, 30);

    DHT11_SetInput(dht);

    /* Response check */
    if (HAL_GPIO_ReadPin(dht->PORT, dht->PIN))
        return 0;

    while (!HAL_GPIO_ReadPin(dht->PORT, dht->PIN));
    while (HAL_GPIO_ReadPin(dht->PORT, dht->PIN));

    /* Read data */
    dht->Humi_Int = DHT11_ReadByte(dht);
    dht->Humi_Dec = DHT11_ReadByte(dht);
    dht->Temp_Int = DHT11_ReadByte(dht);
    dht->Temp_Dec = DHT11_ReadByte(dht);
    dht->Checksum = DHT11_ReadByte(dht);

    sum = dht->Humi_Int + dht->Humi_Dec +
          dht->Temp_Int + dht->Temp_Dec;

    if (sum != dht->Checksum)
        return 0;

    /* Convert to float */
    dht->Temp = (float)dht->Temp_Int + (float)dht->Temp_Dec / 10.0f;
    dht->Humi = (float)dht->Humi_Int + (float)dht->Humi_Dec / 10.0f;

    return 1;
}
