/*
 * AD9833.c
 *
 *  Created on: Sep 10, 2025
 *      Author: Alexander Graf
 */

#include "AD9833.h"
#include "stm32f0xx.h"
#include <stdint.h>



static inline void spi1_write16_nowait(uint16_t w)
{
    while(!(SPI1->SR & SPI_SR_TXE));
    *(__IO uint16_t*)&SPI1->DR = w;
}

static void ad9833_send_word(uint16_t w)
{
    AD_FSYNC_LOW();
    __NOP(); __NOP(); __NOP();
    spi1_write16_nowait(w);
    while (SPI1->SR & SPI_SR_BSY);
    AD_FSYNC_HIGH();
    __NOP(); __NOP();
}


static void ad9833_write_ctrl(uint16_t ctrl) {
	ad9833_send_word(ctrl);
};

static void ad9833_write_freq0(uint32_t freq28) {
    uint16_t lsb = 0x4000 | (uint16_t)(freq28 & 0x3FFF);
    uint16_t msb = 0x4000 | (uint16_t)((freq28 >> 14) & 0x3FFF);
    ad9833_send_word(lsb);      // LSB
    ad9833_send_word(msb);      // MSB
}
static void ad9833_write_phase0(uint16_t phase12)      { ad9833_send_word(0xC000 | (phase12 & 0x0FFF)); }

void ad9833_set_frequency(uint32_t f_hz)
{
    uint64_t num = ((uint64_t)f_hz << 28) + (AD9833_MCLK_HZ/2);
    uint32_t freq28 = (uint32_t)(num / AD9833_MCLK_HZ);
    AD_CS_LOW();
    ad9833_write_ctrl(0x2100);      // B28=1, RESET=1
    ad9833_write_freq0(freq28);     // FREQ0 (LSB -> MSB)
    ad9833_write_phase0(0x0000);    // PHASE0 = 0
    ad9833_write_ctrl(0x2000);      // B28=1, RESET=0 (старт, SIN)
    AD_CS_HIGH();
}

void ad9833_set_waveform(uint8_t w)
{
    uint16_t ctrl = 0x2000; 		// B28=1

    switch (w) {
        case 0:						// Sin: OPBITEN=0, MODE=0
            break;
        case 1:
            ctrl |= 0x0002; 		// Triangle: MODE=1
            break;

        case 2:						// Meander:
            ctrl |= 0x0020; 		// OPBITEN=1
            ctrl |= 0x0008; 		// DIV2=1
            break;
    }
    AD_CS_LOW();
    ad9833_write_ctrl(ctrl);
    AD_CS_HIGH();
};


