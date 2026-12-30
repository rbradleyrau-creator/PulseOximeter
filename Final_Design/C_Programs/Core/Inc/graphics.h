/**
 * @file graphics.h
 * @brief Header file for graphic expansion of ST7735 Driver provided by Controllers Tech. 
 *        Files: 'ST7735.h', 'GFX_FUNCTION.h', & 'fonts.h' are protected via licence and
 *        can only be accessed from Controllers Tech's website linked below.
 * @author Ryan Rau
 * @version 1.1
 * @date August 27th, 2026
 *
 * @see https://controllerstech.com/st7735-1-8-tft-display-with-stm32/#goog_rewarded
 */

#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdbool.h>
#include <stdio.h>
#include "ST7735.h"
#include "stc3115.h"
#include "GFX_FUNCTIONS.h"
#include "main.h"
#include "stm32u0xx_hal.h"

// Port/Pin definitions
#define ST7735_CS_PORT GPIOA
#define ST7735_CS_PIN  GPIO_PIN_2
#define ST7735_DC_PORT GPIOA
#define ST7735_DC_PIN  GPIO_PIN_4
#define ST7735_RST_PORT GPIOA
#define ST7735_RST_PIN  GPIO_PIN_3

// Cosmetic definitions
#define PRGM_NAME "G.Cole OS" 
#define LOAD_DELAY 150

// Additional color definitions (5-6-5)
#define	SOFT_RED    0xF2CB
#define	SOFT_ORANGE 0xFCA7
#define	SOFT_YELLOW 0xFEC6
#define	SOFT_GREEN  0x36E6
#define	SOFT_BLUE   0x631D
#define	SOFT_PURPLE 0xDBFA
#define BACKGROUND_MAIN      0x859F // Main background color (light blue)
#define BACKGROUND_SECONDARY 0x64DE // Seconadary background color for detailing (slightly darker light blue)

// constant declarations
extern const uint16_t HEART_X[];
extern const uint16_t HEART_Y[];
extern const int HEART_PXL_CNT;
extern const uint16_t BOLT_X[];
extern const uint16_t BOLT_Y[];
extern const int BOLT_PXL_CNT;

extern int prevHR;
extern float prevSP02;
extern float prevCharge;
extern bool chargeIconActive;
extern bool altMode;
// Function prototypes
void ST7735_DrawHeart(uint16_t x, uint16_t y, uint16_t color);
void ST7735_DrawBolt(uint16_t x, uint16_t y, uint16_t color);

void updateScreen(I2C_HandleTypeDef *hi2c, int hr, float sp02, bool firstInit); 
void ST7735_LoadingBar(void);

void ST7735_Shutdown(void);

// external required functions
extern bool Charging_Detected(void);
extern HAL_StatusTypeDef STC3115_GetReading(I2C_HandleTypeDef *hi2c, STC3115_Data_t *out);

#endif /* GRAPHICS_H */
