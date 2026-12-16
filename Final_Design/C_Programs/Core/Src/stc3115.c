/**
 * @file stc3115.c
 * @brief c file for interfacing with the STC3115 Fuel Gauge chip
 * @author Ryan Rau
 * @version 1.0
 * @date December 15th, 2026
 */

#include "stc3115.h"

#define I2C_TIMEOUT_MS   100U

/* Small helper: read a 16-bit little-endian register pair starting at
 * "reg" (reg = LSB address, reg+1 = MSB address). */
static HAL_StatusTypeDef STC3115_Read16(I2C_HandleTypeDef *hi2c, uint8_t reg, uint16_t *value)
{
    uint8_t buf[2] = {0};
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(hi2c, STC3115_I2C_ADDR, reg,
                                                 I2C_MEMADD_SIZE_8BIT, buf, 2,
                                                 I2C_TIMEOUT_MS);
    if (status == HAL_OK)
    {
        *value = (uint16_t)((buf[1] << 8) | buf[0]);
    }
    return status;
}

/* Small helper: read a 8-bit little-endian register. */
static HAL_StatusTypeDef STC3115_Read8(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t *value)
{
    return HAL_I2C_Mem_Read(hi2c, STC3115_I2C_ADDR, reg,
                             I2C_MEMADD_SIZE_8BIT, value, 1, I2C_TIMEOUT_MS);
}

// Initialize the Fuel Gauge Device
HAL_StatusTypeDef STC3115_Init(I2C_HandleTypeDef *hi2c)
{
    HAL_StatusTypeDef status;
    uint8_t id = 0;
    uint8_t mode = 0;

    /* 1. Make sure the part answers on the bus at all. Read-only, safe. */
    status = HAL_I2C_IsDeviceReady(hi2c, STC3115_I2C_ADDR, 3, I2C_TIMEOUT_MS);
    if (status != HAL_OK)
    {
        return status;
    }

    /* 2. Confirm we are actually talking to an STC3115. Read-only, safe. */
    status = STC3115_Read8(hi2c, STC3115_REG_ID, &id);
    if (status != HAL_OK)
    {
        return status;
    }
    if (id != STC3115_EXPECTED_ID)
    {
        return HAL_ERROR;
    }

    // Configure Mode
    mode = STC3115_MODE_ALA_ENA | STC3115_MODE_GG_RUN;

    status = HAL_I2C_Mem_Write(hi2c, STC3115_I2C_ADDR, STC3115_REG_MODE,
                                I2C_MEMADD_SIZE_8BIT, &mode, 1, I2C_TIMEOUT_MS);

    // Set up SOC tuning parameters
    // Coulomb Counter Config
    uint16_t CC_CNF = (uint16_t) (((STC3115_RSENSE_MOHM * BATTERY_CAPACITY) / 49.556f) + 0.5f);// Dividing factor is from datasheet
    uint8_t buf_CC[2] = { (uint8_t)(CC_CNF & 0x00FF), (uint8_t)(CC_CNF >> 8) };
    status = HAL_I2C_Mem_Write(hi2c, STC3115_I2C_ADDR, STC3115_REG_CC_CNF,
                             I2C_MEMADD_SIZE_8BIT, buf_CC, 2, I2C_TIMEOUT_MS);
    if (status != HAL_OK)
    {
        return status;
    }

    // Voltage Mode Config 
    uint16_t VM_CNF = (uint16_t) (((BATTERY_RESISTANCE * BATTERY_CAPACITY) / 977.78f) + 0.5f);// Dividing factor is from datasheet
    uint8_t buf_VM[2] = { (uint8_t)(VM_CNF & 0xFF), (uint8_t)(VM_CNF >> 8) };
    status = HAL_I2C_Mem_Write(hi2c, STC3115_I2C_ADDR, STC3115_REG_VM_CNF,
                             I2C_MEMADD_SIZE_8BIT, buf_VM, 2, I2C_TIMEOUT_MS);

    // Return latest status
    return status;

}

// Retrieve the latest reading from the Fuel Gauge
HAL_StatusTypeDef STC3115_GetReading(I2C_HandleTypeDef *hi2c, STC3115_Data_t *out)
{
    HAL_StatusTypeDef status;
    uint16_t raw_soc = 0, raw_voltage = 0;
    uint16_t raw_current_u = 0;
    int16_t  raw_current;

    out->valid = 0;

    status = STC3115_Read16(hi2c, STC3115_REG_SOC, &raw_soc);
    if (status != HAL_OK) return status;

    status = STC3115_Read16(hi2c, STC3115_REG_VOLTAGE, &raw_voltage);
    if (status != HAL_OK) return status;

    status = STC3115_Read16(hi2c, STC3115_REG_CURRENT, &raw_current_u);
    if (status != HAL_OK) return status;
    raw_current = (int16_t)raw_current_u;

    /* --- Conversions ---
     * These scale factors are the documented STC3115 defaults. */
    out->soc_percent   = raw_soc / 512.0f;                 /* 1/512 %/bit */
    out->voltage_mV    = raw_voltage * 2.20f;               /* mV/bit     */
    out->current_mA    = (raw_current * 5.88f) / STC3115_RSENSE_MOHM;
    out->valid = 1;

    return HAL_OK;
}
