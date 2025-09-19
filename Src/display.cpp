/*
 * display.cpp
 *
 *  Created on: Sep 6, 2025
 *      Author: Alexander Graf
 */

#include <display.hpp>
#include <cstring>

/*
 *	Field (abstract)
 *	basic class for preparing bitmap for OLED, validate and storing of their value
 */

Field::Field(uint8_t value, uint8_t maxValue, uint8_t x, uint8_t y, uint8_t columns, uint8_t pages):
	value(value), maxValue(maxValue), x(x), y(y), columns(columns), pages(pages)
{
														// Constructor
};

uint8_t* Field::getBuffer()								// return pointer to bitmap
{
	return nullptr;
}

uint8_t Field::getValue()
{
	return value;
}

void Field::setValue(uint8_t value)						// validate and change the value
{
	if (value > maxValue) {
		if (value == 255) this->value = maxValue;
		else this->value = 0;
		return;
	}
	this->value = value;
};

void Field::incValue(void)
{
	setValue(value + 1);
}

void Field::decValue(void)
{
	setValue(value - 1);
}



/*
 *  SegmentField
 *  output in RAM-buffer of 16-segment fonts sized 16 x 32 pixels
 */
uint16_t SegmentField::buffer[16][2] = {0};
uint32_t* SegmentField::pBuffer_uint32_t = (uint32_t*) buffer;
const uint16_t SegmentField::segmentDiagonal[] =
{
		0b0000000000000011,
		0b0000000000001110,
		0b0000000000111000,
		0b0000000111100000,
		0b0000011100000000,
		0b0001110000000000,
		0b0111000000000000,
		0b1100000000000000
};


void SegmentField::drawHorizontalLine(uint8_t x, uint8_t y)
{
	uint32_t HLine = (1 << y);
	for (uint8_t i = x; i < (x + 7); ++i) {
		pBuffer_uint32_t[i] |= HLine;
	}
}

void SegmentField::drawSegmentFont(uint16_t font) {
	static const uint16_t vLine = 0b1111111111111111;
	uint8_t k;
	for (uint8_t i  = 0; i < 15; ++i) pBuffer_uint32_t [i] = 0;		// clear the buffer
	// Parsing of 16-bit font-code and drawing a 16-segment-character in the buffer
	if (font & 1) drawHorizontalLine(7, 0);
	if (font & 1 << 1 ) drawHorizontalLine(1, 0);
	if (font & 1 << 2) buffer[14][0] |= vLine;
	if (font & 1 << 3) {
		k = 7;
		for (uint8_t i = 7; i < 15; ++i) {
			buffer[i][0] |= segmentDiagonal[k];
			--k;
		}
	}
	if (font & 1 << 4) buffer[7][0] |= vLine;
	if (font & 1 << 5) {
		for (uint8_t i = 0; i < 8; ++i) buffer[i][0] |= segmentDiagonal[i];
	}
	if (font & 1 << 6) buffer[0][0] |= vLine;
	if (font & 1 << 7) drawHorizontalLine(7, 15);
	if (font & 1 << 8) drawHorizontalLine(0, 15);
	if (font & 1 << 9) buffer[14][1] = vLine;
	if (font & 1 << 10) {
		k = 0;
		for (uint8_t i = 7; i < 15; ++i) {
			buffer[i][1] |= segmentDiagonal[k];
			++k;
		}
	}
	if (font & 1 << 11) buffer[7][1] |= vLine;
	if (font & 1 << 12) {
		k = 7;
		for (uint8_t i = 0; i < 8; ++i) {
			buffer[i][1] |= segmentDiagonal[k];
			--k;
		}
	}
	if (font & 1 << 13)	buffer[0][1] |= vLine;
	if (font & 1 << 14)	drawHorizontalLine(7, 31);
 	if (font & 1 << 15) drawHorizontalLine(0, 31);
};


uint8_t* SegmentField::getBuffer()
{
	return (uint8_t *)buffer;
};




/*
 * 	NumericField: 	16-segment font for displaying numbers
 */
const uint16_t NumericField::font[] =
{
		0b1110001001000111,		// 0
		0b0000001000001100,		// 1
	    0b1110000110000111,		// 2
		0b1100001010000111,		// 3
		0b0000001111000100,		// 4
		0b1100001111000011,		// 5
		0b1110001111000010,		// 6
		0b0000001000000111,		// 7
		0b1110001111000111,		// 8
		0b0100001111000111,		// 9
		0b0000000000000000		// empty
};

uint8_t* NumericField::getBuffer()
{
	drawSegmentFont(font[value]);
	return (uint8_t*)&buffer;
}


/*
 *  WaveformField
 *  -------------
 */

uint16_t WaveformField::animationBuffer[WAVEFORM_FIELD_WIDTH];
uint8_t WaveformField::curAnimationFrame = 0;

const uint16_t WaveformField::bitmap[3][WAVEFORM_FIELD_WIDTH] =
{
	{
		0b0000000011100000,
		0b0000000000011000,
		0b0000000000000100,
		0b0000000000000010,
		0b0000000000000010,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000010,
		0b0000000000000010,
		0b0000000000000100,
		0b0000000000011000,
		0b0000000011100000,
		0b0000011100000000,
		0b0001100000000000,
		0b0010000000000000,
		0b0100000000000000,
		0b0100000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b0100000000000000,
		0b0100000000000000,
		0b0010000000000000,
		0b0001100000000000,
		0b0000011100000000
	},
	{
		0b0000000001000000,
		0b0000000000100000,
		0b0000000000010000,
		0b0000000000001000,
		0b0000000000000100,
		0b0000000000000011,
		0b0000000000000100,
		0b0000000000001000,
		0b0000000000010000,
		0b0000000000100000,
		0b0000000001000000,
		0b0000000010000000,
		0b0000000100000000,
		0b0000001000000000,
		0b0000010000000000,
		0b0000100000000000,
		0b0001000000000000,
		0b0110000000000000,
		0b0001000000000000,
		0b0000100000000000,
		0b0000010000000000,
		0b0000001000000000,
		0b0000000100000000,
		0b0000000010000000

	},
	{
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000,
		0b1111111111111111,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b0000000000000001,
		0b1111111111111111,
		0b1000000000000000,
		0b1000000000000000,
		0b1000000000000000

	},
};


uint8_t* WaveformField::getBuffer()
{
	return (uint8_t*)&bitmap[value][0];
}

uint8_t* WaveformField::getAnimationBuffer()
{
	curAnimationFrame++;
	if (curAnimationFrame == WAVEFORM_FIELD_WIDTH) {
		curAnimationFrame = 0;
	}
	uint8_t knee = WAVEFORM_FIELD_WIDTH-curAnimationFrame;
	std::memcpy(animationBuffer, &bitmap[value][curAnimationFrame], (knee * 2));
	std::memcpy(&animationBuffer[knee], &bitmap[value][0], (curAnimationFrame * 2));
	return (uint8_t*)&animationBuffer[0];
}


/*
 * HzField
 * -------
 */
const uint16_t HzField::bitmap[] =
{
		0b1111111111111100,
		0b0000001100000000,
		0b0000011110000000,
		0b0000110011000000,
		0b0011000001100000,
		0b0110000000011000,
		0b1000000000000100,
		0b0000000000000000,
		0b1111111111111100,
		0b0000000100000000,
		0b0000000100000000,
		0b0000000100000000,
		0b0000000100000000,
		0b0000000100000000,
		0b0000000100000000,
		0b1111111111111100,
		0b0000000000000000,
		0b1100000000100000,
		0b1010000000100000,
		0b1011100000100000,
		0b1000110000100000,
		0b1000011100100000,
		0b1000000110100000,
		0b1000000001100000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000,
		0b0000000000000000
};

uint8_t* HzField::getBuffer() {
	return (uint8_t*)&bitmap[(value==0)?0:8];
}


