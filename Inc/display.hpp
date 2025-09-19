/*
 * display.h
 *
 *  Created on: Sep 6, 2025
 *      Author: Alexander Graf
 */

#ifndef INC_DISPLAY_HPP_
#define INC_DISPLAY_HPP_

#include <stdint.h>

class Field {
public:
	uint8_t value;
	uint8_t maxValue;
	uint8_t x;
	uint8_t y;
	uint8_t columns;
	uint8_t pages;
	Field(uint8_t value, uint8_t maxValue, uint8_t x, uint8_t y, uint8_t columns, uint8_t pages);
	virtual uint8_t* getBuffer();
	uint8_t getValue();
	void setValue(uint8_t value);
	void incValue();
	void decValue();
};


class SegmentField : public Field {
public:
	using Field::Field;
	static uint16_t buffer[16][2];
	static uint32_t *pBuffer_uint32_t;
	static const uint16_t segmentDiagonal[];
	uint8_t* getBuffer() override;
	void drawHorizontalLine(uint8_t x, uint8_t y);
	void drawSegmentFont(uint16_t font);
};


class NumericField : public SegmentField {
public:
	using SegmentField::SegmentField;
	uint8_t* getBuffer() override;
	static const uint16_t font[];
};


#define WAVEFORM_FIELD_WIDTH 24

class WaveformField : public Field {
public:
	using Field::Field;
	static const uint16_t bitmap[3][WAVEFORM_FIELD_WIDTH];
	static uint16_t animationBuffer[WAVEFORM_FIELD_WIDTH];
	static uint8_t curAnimationFrame;
	uint8_t* getBuffer() override;
	uint8_t* getAnimationBuffer();
};


#define HZ_FIELD_WIDTH 24

class HzField : public Field {
public:
	using Field::Field;
	static const uint16_t bitmap[];
	uint8_t* getBuffer() override;
};

#endif /* INC_DISPLAY_HPP_ */
