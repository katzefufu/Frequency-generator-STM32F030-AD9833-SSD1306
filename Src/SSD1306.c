/*
 *  SSD1306.c
 *	SSD1306 OLED-display driver / I2C
 *  Created on: Jul 28, 2025
 *      Author: Alexander Graf
 */

#include "SSD1306.h"
#include "stm32f0xx.h"
#include "stdio.h"
#include "stdbool.h"


/*
 * Send array of byte-commands to SSD1306 via I2C
 */
void ssd1306_cmds(const uint8_t* cmds, uint16_t size) {
    while (I2C1->ISR & I2C_ISR_BUSY);
    I2C1->CR2 = SSD1306_I2C_ADDR | ((size + 1) << 16) | I2C_CR2_START | I2C_CR2_AUTOEND;
    I2C1->TXDR = SSD1306_CMD;  				// control byte = 0x00 ("is command")
    for (uint16_t i = 0; i < size; i++) {
        while (!(I2C1->ISR & I2C_ISR_TXIS));
        I2C1->TXDR = cmds[i];
    }
    while (!(I2C1->ISR & I2C_ISR_STOPF));
    I2C1->ICR |= I2C_ICR_STOPCF;
};


/*
 * Send a buffer to display
 */
void ssd1306_displayBuffer(const uint8_t* buffer, uint8_t x, uint8_t y, uint8_t columns, uint8_t pages, uint8_t opacity) {
	// send commands and the buffer-data to display
	uint8_t cmds[] = {
			0x21,               // Set column address
			x, x + columns - 1,
            0x22,               // Set page address
			y, y + pages - 1
	};
	uint8_t bufferSize = columns * pages;	// bytes in buffer
    ssd1306_cmds(cmds, sizeof(cmds));
    I2C1->CR2 = SSD1306_I2C_ADDR | (bufferSize + 1) << I2C_CR2_NBYTES_Pos | I2C_CR2_AUTOEND | I2C_CR2_START;
    I2C1->TXDR = 0x40;
    switch (opacity) {
	case 0:
    	for (uint8_t i = 0; i < bufferSize; i++) {
    		while(!(I2C1->ISR & I2C_ISR_TXIS));
    		I2C1->TXDR = buffer[i];
    	}
    	break;
    case 1:
    	uint8_t ditheringMask = 0b01010101;
    	for (uint8_t i = 0; i < bufferSize; i++) {
    		while(!(I2C1->ISR & I2C_ISR_TXE));
    		I2C1->TXDR = buffer[i] & ~ditheringMask;
    		if ((i+1) % pages == 0)						// It's a time to shift the dithering-mask
    		{
    			if (ditheringMask & 1) 					// low-order bit is 1?
    				ditheringMask = ditheringMask << 1;	// - shift the mask to left
    			else
    				ditheringMask = ditheringMask >> 1;	// - shift the mask to right
    		}
    	}
    	break;
    default:
       	for (uint8_t i = 0; i < bufferSize; i++) {
        	while(!(I2C1->ISR & I2C_ISR_TXIS));
        	I2C1->TXDR = 0;
        }
    	break;
    }
 	while (!(I2C1->ISR & I2C_ISR_STOPF));
    	I2C1->ICR |= I2C_ICR_STOPCF;
}


// Initialization

void ssd1306_init(void) {
    static const uint8_t init_seq[] = {
        0xAE,      		// Display OFF
        0xD5, 0x80, 	// Clock div
        0xA8, 0x1F, 	// Multiplex ratio
        0xD3, 0x00, 	// Offset
        0x40,       	// Start line
        0x8D, 0x14, 	// Charge pump ON
        0x20, 0x01, 	// Addressing mode: 00-horizontal 01-vertical
        0xA1,       	// Segment remap
        0xC8,       	// COM output scan dir
        0xDA, 0x02, 	// COM pins config
        0x81, 0xCF, 	// Contrast
        0xD9, 0xF1, 	// Pre-charge
        0xDB, 0x40, 	// VCOMH level
        0xA4,       	// Resume RAM content
        0xA6,       	// Normal display
        0xAF        	// Display ON
    };
    ssd1306_cmds(init_seq, sizeof(init_seq));
};


// Fill screen with a maskbyte

void ssd1306_fillScreen(uint8_t mask) {
	uint8_t cmds[] = {
			0x21,               // Set column address
			0x00, DISPLAY_WIDTH - 1,
            0x22,               // Set page address
			0x00, 3,
	};

    ssd1306_cmds(cmds, sizeof(cmds));

    for (uint8_t i = 0; i < 4; ++i) {
    	if (i == 0) {
    	    I2C1->CR2 = SSD1306_I2C_ADDR | (129 << I2C_CR2_NBYTES_Pos)
    	         		| I2C_CR2_RELOAD | I2C_CR2_START;
    	    while (!(I2C1->ISR & I2C_ISR_TXIS));
    	    I2C1->TXDR = 0x40;
    	}
    	else {
    		I2C1->CR2 = (128 << I2C_CR2_NBYTES_Pos) | I2C_CR2_RELOAD;
    	}

    	for (uint8_t col = 0; col < 128; col++) {
    		while (!(I2C1->ISR & I2C_ISR_TXIS));
    		I2C1->TXDR = mask;
    	}
		while(!(I2C1->ISR & I2C_ISR_TCR));
    }
    I2C1->CR2 |= I2C_CR2_STOP;
    while (!(I2C1->ISR & I2C_ISR_STOPF));
    I2C1->ICR = I2C_ICR_STOPCF;
}





