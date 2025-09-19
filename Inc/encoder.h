/*
 * encoder.h
 *
 * Incremental Encoder Driver with anti-bounce processing
 *
 *  Created on: Jun 30, 2025
 *      Author: Alexander Graf
 */

#ifndef INC_ENCODER_H_
#define INC_ENCODER_H_

#include "stm32f0xx.h"

#define ENCODER_GPIO	GPIOA			// A port to which the encoder is connected


#define ENCODER_REG_CW			0b001	// was clockwise rotated
#define ENCODER_REG_CCW			0b010	// was counter clockwise rotated
#define ENCODER_REG_BUTTON		0b100	// was the button pressed

extern uint8_t encoder_REG;

void EncoderDigitizing(void);			// Polling of encoder-pins. These be called by timer-interruptions


#endif /* INC_ENCODER_H_ */
