/**
 * @file stc3115.h
 * @brief Header file for interfacing with the STC3115 Fuel Gauge chip
 * @author Ryan Rau
 * @version 1.0
 * @date December 15th, 2026
 */

#ifndef STC3115_H
#define STC3115_H

#include <stdint.h>
#include "stm32u0xx_hal.h"

/* ---- I2C address ---------------------------------------------------- */
/* STC3115 7-bit I2C address is 0x70. HAL wants it pre-shifted (8-bit form
 * used as "DevAddress" in HAL_I2C_Mem_* calls). */
#define STC3115_I2C_ADDR            (0x70U << 1)

/* ---- Register map (subset actually used by this driver) -------------- */
#define STC3115_REG_MODE            0x00U  // read/write (this driver only ORs in GG_RUN)
#define STC3115_REG_CTRL            0x01U  // NEVER WRITTEN BY THIS DRIVER - see note above
#define STC3115_REG_SOC             0x02U  // 16-bit, 1/512 % per LSB
#define STC3115_REG_CURRENT         0x06U  // 16-bit signed
#define STC3115_REG_VOLTAGE         0x08U  // 16-bit unsigned
#define STC3115_REG_TEMPERATURE     0x0AU  // 8-bit signed, 1 degC per LSB
#define STC3115_REG_CC_CNF          0x0FU  // Maximum "coloumbs", allowing for accurate SOC
#define STC3115_REG_VM_CNF          0x12U  // Maximum "coloumbs", allowing for accurate SOC
#define STC3115_REG_ID              0x18U  // should read 0x14 on genuine STC3115
#define STC3115_REG_COUNTER         0x04U  // Number of conversion performed

/* ---- MODE register bits ---------------------------------------------- */
#define STC3115_MODE_VMODE          (1U << 0) /* 0 = Mixed Mode, 1 = LP mode */
#define STC3115_MODE_ALA_ENA        (1U << 3) /* 0 = disabled, 1 = enabled */
#define STC3115_MODE_GG_RUN         (1U << 4) /* 0 = standby, 1 = running */
#define STC3115_MODE_FORCE_CC       (1U << 5)
#define STC3115_MODE_FORCE_VM       (1U << 6)

#define STC3115_EXPECTED_ID         0x14U

// Device Specific Values
#define STC3115_RSENSE_MOHM         100.0f
#define BATTERY_CAPACITY            105.0f  // in mAh
#define BATTERY_RESISTANCE          300.0f  // in mOhm (estimate)

/* ---- Data container ---------------------------------------------------*/
typedef struct {
    float   soc_percent;      /* state of charge, 0.0 - 100.0 %          */
    float   voltage_mV;       /* battery voltage in millivolts           */
    float   current_mA;       /* battery current in mA (+ = charging)    */
    uint8_t valid;            /* 1 if this reading came back successfully */
} STC3115_Data_t;

/**
 * @brief  Initializes the STC3115 connection: verifies the device ID over
 *         I2C and starts the gas gauge (sets GG_RUN in the MODE register).
 * @param  hi2c  Pointer to the HAL I2C handle for I2C1.
 * @retval HAL_OK on success, HAL_ERROR / HAL_TIMEOUT otherwise.
 */
HAL_StatusTypeDef STC3115_Init(I2C_HandleTypeDef *hi2c);

/**
 * @brief  Reads fresh SOC/voltage/current values from the
 *         STC3115 over I2C and returns them. 
 * @param  hi2c Pointer to the HAL I2C handle for I2C1.
 * @param  out  Pointer to a struct that will be filled with the reading.
 * @retval HAL_OK on success, HAL_ERROR / HAL_TIMEOUT otherwise.
 */
HAL_StatusTypeDef STC3115_GetReading(I2C_HandleTypeDef *hi2c, STC3115_Data_t *out);

#endif /* STC3115_H */