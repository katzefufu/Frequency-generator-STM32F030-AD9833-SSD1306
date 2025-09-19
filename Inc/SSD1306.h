/*
 * SSD1306.h
 *
 *  Created on: Jul 28, 2025
 *      Author: info
 */


#ifndef INC_SSD1306_H_
#define INC_SSD1306_H_

#include <stdint.h>



#define FREQ_MHZ	(48)
#define SSD1306_I2C_ADDR (0x3C << 1)  // 8-битный формат адреса
#define SSD1306_CMD  0x00
#define SSD1306_DATA 0x40

#define DISPLAY_WIDTH 128


void ssd1306_fillScreen(uint8_t mask);
void ssd1306_init(void);
void ssd1306_displayBuffer(const uint8_t* buffer, uint8_t x, uint8_t y, uint8_t columns, uint8_t pages, uint8_t opacity);


#endif /* INC_SSD1306_H_ */
