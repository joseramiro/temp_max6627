/**
 * @file plib_max6627.c
 * @brief Pilote pour le MAX6927 (capteur de température)
 * @author Ramiro Najera
 * @version 1.0.3
 * @date 2025-04-24
 * @copyright Copyright (c) 2025
 */

#include <string.h>
#include "plib_max6627.h"

// Static functions

static void MAX6627_Read_Byte(SPI_t *spi, uint8_t* data);
static void MAX6627_Read_Buffer(SPI_t *spi, uint8_t* data, uint16_t size);
static void MAX6627_StartTranmission(SPI_t *spi);
static void MAX6627_EndTranmission(SPI_t *spi);

// Public API

void MAX6627_ReadTemperatureReg(SPI_t *spi, uint8_t* readData)
{
    // Start tranmission
    MAX6627_StartTranmission(spi);
    // Read register 
    MAX6627_Read_Buffer(spi, readData, MAX6627_TEMP_REG_SIZE);
    // Stop tranmission
    MAX6627_EndTranmission(spi);
}

void MAX6627_UpdateTemperature(MAX6627_t* obj)
{
    uint8_t rawTemperature[2];
    union IntUsCharUnion convertedTemperature;

    // Read raw register
    MAX6627_ReadTemperatureReg(&obj->spi, rawTemperature);
    memcpy(&convertedTemperature.IntValue, &rawTemperature, 2);

    // Right shift (bit 2-bit 0 from register unused)
    convertedTemperature.IntValue = (convertedTemperature.IntValue >> 3);

    // Sign-extend 13-bit value (bit 12 is the sign bit)
    if (convertedTemperature.IntValue & MAX6627_SIGNESS_MASK)  // If negative
    {
        //rawData.IntValue |= 0xFFFFE000;  // Sign-extend to 32 bits
        convertedTemperature.IntValue |= MAX6627_TEMPERATURE_MASK;  // Sign-extend to 16 bits
    }

    // Update temperature vlaue in float
    obj->temperature = convertedTemperature.IntValue * MAX6627_TEMP_COEFF;
}

float MAX6627_GetTemperature(MAX6627_t* obj)
{
    return obj->temperature;
}

// Static functions

static void MAX6627_Read_Byte(SPI_t *spi, uint8_t* data)
{
    if(spi->Read)
        spi->Read(data, 1);
}

static void MAX6627_Read_Buffer(SPI_t *spi, uint8_t* data, uint16_t size)
{
    for(uint8_t i = 0; i < size; i++)
    {
        MAX6627_Read_Byte(spi, &data[i]);
    } 
}

static void MAX6627_StartTranmission(SPI_t *spi)
{
    if(spi->pinEN.Clear != NULL)
        spi->pinEN.Clear();
    if(spi->pinCS.Clear != NULL) 
        spi->pinCS.Clear();
}

static void MAX6627_EndTranmission(SPI_t *spi)
{
    if(spi->pinCS.Set != NULL)
        spi->pinCS.Set();
    if(spi->pinEN.Set != NULL)
        spi->pinEN.Set();
}