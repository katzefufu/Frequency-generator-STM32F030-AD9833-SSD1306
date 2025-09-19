/*
 * AD9833.h
 *
 *  Created on: Sep 10, 2025
 *      Author: Alexander Graf
 */

#ifndef INC_AD9833_H_
#define INC_AD9833_H_


#define AD9833_MCLK_HZ  25000000UL   // 25 MHz
#define AD_CS_LOW()     (GPIOA->BRR  = GPIO_BRR_BR_13)
#define AD_CS_HIGH()    (GPIOA->BSRR = GPIO_BSRR_BS_13)
#define AD_FSYNC_LOW()  (GPIOA->BRR  = GPIO_BRR_BR_6)
#define AD_FSYNC_HIGH() (GPIOA->BSRR = GPIO_BSRR_BS_6)


#include <stdint.h>
void ad9833_set_frequency(uint32_t f_hz);
void ad9833_set_waveform(uint8_t w);


#endif /* INC_AD9833_H_ */
