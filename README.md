# Frequency-generator-STM32F030-AD9833-SSD1306

Frequency Generator for range 1 Hz - 12,5 MHz based on AD9833

(c) 2025 Alexander Graf

MCU			: STM32F030F4P6

Display			: OLED 128x32 based on SSD1306

Control			: 2-ch. encoder with button

Frequency generator	: programmable, AD9833

***

An interface has been implemented, consisting of a screen that displays frequency and modes, and an encoder that allows changing these parameters. In "edit mode" by pressing the encoder button, the user selects a parameter, and by turning the encoder, the parameter is changed. If the user does not make any changes for a certain amount of time (approximately 2 seconds), the system switches to signal generation mode. Meanwhile, an animation "Waveform" is displayed on the screen.  If the button is pressed or the encoder is turned, the circuit enters "edit-mode".

Most of the code is an implementation of the user interface. For this, a low-level driver for the SSD1306 display was created to transmit data buffer via I2C (SSD1306.c). The preparation of this buffer is handled by the dispay.cpp shell, in which both sprite output and the generation of 16-segment characters are implemented, as well as the 'dithering' effect for the displayed images. The encoder driver (encoder.c) provides for connecting the encoder to regular GPIOs, - the STM32 timer in encoder mode is not used due to the absence of corresponding pins in this version of the STM32F030 microcontroller.

The CMSIS library and standard STL libraries were used for writing the code.
