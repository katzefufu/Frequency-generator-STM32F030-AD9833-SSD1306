/*
 * Incremental Encoder Driver with anti-bounce processing
 *
 *  Created on: Jun 30, 2025
 *      Author: Alexander Graf
 */

#include "encoder.h"
#include "stdint.h"
#include "stm32f0xx.h"
#include "stdio.h"


uint8_t encoder_GPIO_IDR[3] = {
		GPIO_IDR_0,						// Pin of ch.0 of encoder
		GPIO_IDR_1,						// Pin of ch.1 of encoder
		GPIO_IDR_2						// Pin of Button of encoder
};

uint8_t encoder_REG;					// Bit-Flags:
										// ENCODER_REG_CW .._CCW  - encoder was rotated
										// .._BUTTON - button was pressed
										// !The flags must be cleaned after processing in main-routine!

// Global variables
uint8_t stateBuffer[3];					// Buffers for 3 channels (0, 1, Button)
volatile uint16_t stableState = 0;		// Filtered (anti-bounce) current state of encoder-pins


/*	Read GPIO-pins of Encoder with anti-bounce routine then set encoder_REG bit-flags
 *	(the function must be called by Timer-Interrupts)
*/

void EncoderDigitizing(void) {
	for (uint8_t i = 0; i < 3; ++i) {							// 3 channels are processed
		stateBuffer[i] = stateBuffer[i] << 1;					// History of last 8 statements of current channel i, shift all bits left
		if (ENCODER_GPIO->IDR & encoder_GPIO_IDR[i]) {			// Is the channel actually in the "1" state?
			stateBuffer[i] |= 0x01;								// Set lower bit as "1" state
			if (stateBuffer[i] == 0xFF) {						// Is the channel in a stable state (all 8 last statements are "1")?
				if ((stableState & encoder_GPIO_IDR[i]) == 0) {	// Will the "stable state" change right now?
					stableState |= encoder_GPIO_IDR[i];			// Set stable 1-state for the channel as GPIO-pin mask (bit number = GPIO-pin number)
					switch (i) {
					case 0:		// Channel 0
						if (stableState & encoder_GPIO_IDR[1])	// B-channel has already a stable 1-state?
							encoder_REG = ENCODER_REG_CW;		// - is rotated CW
						break;
					case 1:		// Channel 1
						if (stableState & encoder_GPIO_IDR[0])	// A-channel has already a stable 1-state?
							encoder_REG = ENCODER_REG_CCW;		// - is rotated CCW
						break;
					case 2:		// Button
						encoder_REG = ENCODER_REG_BUTTON;
						break;
					};
				};
			}
		} else 													// The Channel is actually in "0"-state.
		if (stateBuffer[i] == 0)								// is a stable state?
			stableState &= ~encoder_GPIO_IDR[i];				// - set stable 0-state for this channel
	};
}
