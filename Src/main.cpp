
#include "display.hpp"
#include "main.h"


#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f0xx.h"
#include "SSD1306.h"
#include "stdio.h"
#include "encoder.h"
#include "AD9833.h"

#ifdef __cplusplus
}
#endif


/*
 *	Define's
 */
#define IDLE_TIME 20000						// user idle time to exit edit mode (100 x mcs)
#define BLINK_TIME 1000
#define FREQUENCY_HZ_MAXIMAL	12500000

/*
 * 	Variables
 */
NumericField digit1(0, 9, 0, 0, 16, 4);		// uint8_t value, uint8_t maxValue, uint8_t x, uint8_t y, uint8_t columns, uint8_t pages
NumericField digit2(0, 9, 19, 0, 16, 4);
NumericField digit3(0, 9, 40, 0, 16, 4);
NumericField digit4(0, 9, 59, 0, 16, 4);
NumericField digit5(0, 9, 78, 0, 16, 4);
WaveformField waveformField(0, 2, DISPLAY_WIDTH - WAVEFORM_FIELD_WIDTH - 1, 0, WAVEFORM_FIELD_WIDTH, 2);
HzField hzField(1, 1, DISPLAY_WIDTH - HZ_FIELD_WIDTH - 1, 2, HZ_FIELD_WIDTH, 2);
Field *fields[7] = {&digit1, &digit2, &digit3, &digit4, &digit5, &waveformField, &hzField};
volatile uint32_t _idleTimer = 0;
volatile uint32_t _blinkTimer = 0;
uint8_t _cursor = 0;
static uint8_t _opacity = 0;


/*
 *	Functions
 */

void displayCurrentField(uint8_t op) {
	ssd1306_displayBuffer(fields[_cursor]->getBuffer(), fields[_cursor]->x, fields[_cursor]->y, fields[_cursor]->columns, fields[_cursor]->pages, op);
};


void displayAllFields(uint8_t opacity) {
	for (uint8_t i = 0; i < 7; ++i) {
		if (fields[i]->value != 0 || opacity != 1) {
			opacity = 0;
		}
		ssd1306_displayBuffer(fields[i]->getBuffer(), fields[i]->x, fields[i]->y, fields[i]->columns, fields[i]->pages, opacity);
	}
}


uint32_t extractFrequencyValue() {
	uint32_t temp = 0;
	for (uint8_t i = 0; i < 5; ++i) {
		temp *= 10;
		temp += fields[i]->value;
	}
	if (hzField.value == 1) temp *= 1000;		// if "kHz" calculate freq in Hz
	if (temp > FREQUENCY_HZ_MAXIMAL) temp = 0;				// maximal 12.5 Mhz
	return temp;
}

void mySysTick_callback(void) {
	EncoderDigitizing();
	if (encoder_REG != 0) {					// reset idle-timer when encoder was touched
		_idleTimer = 0;
	} else
		if (_idleTimer < IDLE_TIME) _idleTimer++;
	++_blinkTimer;
	switch(_blinkTimer) {
	case BLINK_TIME:
		_opacity = 0;
		break;
	case (BLINK_TIME * 2):
		_opacity = 1;
		_blinkTimer = 0;
		break;
	};
}


extern "C" void SysTick_Handler(void)
{
	mySysTick_callback();
}


/*
 * 	Main Routine
 */
int main(void)
{
	initHardware();
	uint8_t prevOpacity = _opacity;
	// Main cycle
	while (1) {
		displayAllFields(0);
		while (_idleTimer < IDLE_TIME)						// "edit-mode" cycle
		{
			if (_opacity != prevOpacity) {					// _opacity was changed
				displayCurrentField(_opacity);				//  - it's time to redraw the field
				prevOpacity = _opacity;
			}
			switch (encoder_REG) {
			case ENCODER_REG_CW:
				fields[_cursor]->decValue();
				break;
			case ENCODER_REG_CCW:
				fields[_cursor]->incValue();
				break;
			case ENCODER_REG_BUTTON:
				displayCurrentField(0);
				_cursor++;
				if (_cursor == 7) _cursor = 0;
				break;
			default:
				continue;
			}
			encoder_REG = 0;								// it's a one of case's
		};
		// leave the edit-mode cycle wenn _idleTimer = IDLE_TIME
		uint32_t frequency = extractFrequencyValue();
		if (frequency) {									// was the frequency set correctly?
			displayAllFields(1);
			ad9833_set_frequency(frequency);
			ad9833_set_waveform(waveformField.getValue());
			uint32_t temp = 0;
			while (encoder_REG == 0) {						// show-mode
				if (_opacity != 1) {
					temp = 0;
				} else if (temp == 0) {
					ssd1306_displayBuffer(waveformField.getAnimationBuffer(), waveformField.x, waveformField.y, waveformField.columns, waveformField.pages, 0);
					temp = 1;
				};
			};
			encoder_REG = 0;
		} else
			_idleTimer = 0;
	};
};



/*
 * Hardware Setup
 */
static inline void initHardware(void) {

	// HSE turn on and wait for it's ready
	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0);
	// PLL configuration
	RCC->CR &= ~RCC_CR_PLLON;										// PLL turn off
	while (RCC->CR & RCC_CR_PLLRDY);
	RCC->CFGR |= RCC_CFGR_PLLSRC_HSE_PREDIV | RCC_CFGR_PLLMUL6;		// PLL source = HSE
	RCC->CR |= RCC_CR_PLLON;										// PLL turn on
	while ((RCC->CR & RCC_CR_PLLRDY) == 0);
	// Flash memory configuration
	FLASH->ACR |= FLASH_ACR_LATENCY | FLASH_ACR_PRFTBE;				// Set latency to 1 and enable Prefetch buffer
	while ((FLASH->ACR & FLASH_ACR_PRFTBS) == 0);
	// System clocks & AHB
	RCC->CFGR |= RCC_CFGR_SW_PLL;									// PLL selected as system clock
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
	RCC->CR |= RCC_CR_CSSON;										// Clock Security System enable
	RCC->AHBENR |= RCC_AHBENR_GPIOAEN;								// Clock for GPIOA
	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;							// Clock for SYSCFG
	// I2C configuration - PA9 (SCL), PA10 (SDA)
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;								// I2C1 clock enable
	GPIOA->MODER |= GPIO_MODER_MODER9_1 | GPIO_MODER_MODER10_1;		// Set alternate function for PA9 & PA10
	GPIOA->AFR[1] |= (GPIO_AF4_I2C1 << GPIO_AFRH_AFSEL9_Pos);		// Select AF4 (I2C) for PA9
	GPIOA->AFR[1] |= (GPIO_AF4_I2C1 << GPIO_AFRH_AFSEL10_Pos);		// Select AF4 (I2C) for PA10
	GPIOA->OTYPER |=
			GPIO_OTYPER_OT_9 | GPIO_OTYPER_OT_10;					// PA9 & PA10 open-drain
	GPIOA->OSPEEDR |=												// PA9 & PA10 high speed
			(0b11 << GPIO_OSPEEDR_OSPEEDR9_Pos)
			| (0b11 << GPIO_OSPEEDR_OSPEEDR10_Pos);
	I2C1->CR1 &= ~I2C_CR1_PE;										// Disable I2C Peripheral
	I2C1->TIMINGR =	0x00B01A4B; 									// PRESC=0 SCLDEL=11 SDADEL=0 SCLH=26 SCLL=75
	I2C1->CR1 |= I2C_CR1_PE;		 								// Enable I2C Peripheral
	// Encoder's GPIO: PA0 - channel 0, PA1 - channel 1, PA2 - button
	GPIOA->PUPDR |= GPIO_PUPDR_PUPDR0_1;							// PA0 pull-down
	GPIOA->PUPDR |= GPIO_PUPDR_PUPDR1_1;							// PA1 pull-down
	GPIOA->PUPDR |= GPIO_PUPDR_PUPDR2_1;							// PA2 pull-down
	// SSD1306 OLED initialization & output
	ssd1306_init();
	ssd1306_fillScreen(0);
	// callback-function with EncoderDigitizing() will called by Systick every 100 mcs
	SysTick->LOAD = (FREQ_MHZ * 100);
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_TICKINT_Msk
			| SysTick_CTRL_CLKSOURCE_Msk
			| SysTick_CTRL_ENABLE_Msk;
	// AD9833
    RCC->AHBENR  |= RCC_AHBENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    // PA5=SCK (AF0), PA7=MOSI (AF0)
    GPIOA->MODER  &= ~(GPIO_MODER_MODER5_Msk | GPIO_MODER_MODER7_Msk);
    GPIOA->MODER  |=  (0x2U << GPIO_MODER_MODER5_Pos) | (0x2U << GPIO_MODER_MODER7_Pos);
    GPIOA->AFR[0] &= ~((0xFU << (5*4)) | (0xFU << (7*4)));    		 // AF0
    // PA3 - CS, PA6 - FSYNC
    GPIOA->MODER  &= ~(GPIO_MODER_MODER3_Msk | GPIO_MODER_MODER6_Msk);
    GPIOA->MODER  |=  (0x1U << GPIO_MODER_MODER3_Pos) | (0x1U << GPIO_MODER_MODER6_Pos);
    GPIOA->OTYPER &= ~(GPIO_OTYPER_OT_13 | GPIO_OTYPER_OT_6);
    GPIOA->OSPEEDR|= (0x3U << GPIO_OSPEEDR_OSPEEDR13_Pos) | (0x3U << GPIO_OSPEEDR_OSPEEDR6_Pos);
    GPIOA->PUPDR  &= ~(GPIO_PUPDR_PUPDR13_Msk | GPIO_PUPDR_PUPDR6_Msk);
    AD_CS_HIGH();
    AD_FSYNC_HIGH();
    // SPI1: master, 16 bit, MSB first, MODE 2 (CPOL=1, CPHA=0)
    SPI1->CR1 = 0;
    SPI1->CR2 = 0;
    SPI1->CR2 |= (15U << SPI_CR2_DS_Pos);    // 16-bit frame
    SPI1->CR1 |= SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI1->CR1 |= SPI_CR1_CPOL;
    SPI1->CR1 &= ~SPI_CR1_CPHA;
    SPI1->CR1 |= SPI_CR1_SPE;
}



void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
