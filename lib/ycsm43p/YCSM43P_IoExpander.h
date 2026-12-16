/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#pragma once
#ifdef YCSM43P

#include <stdint.h>
#include <stdbool.h>
#include <mutex>
#include <Wire.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"

/**
 * NCA9555 / TCA9555 pin indices (0..7 = Port 0 P0.0..P0.7, 8..15 = Port 1 P1.0..P1.7)
 *
 * Port 0:
 *   P0.0 LCD_CS
 *   P0.1 TP_RST
 *   P0.2 LCD_RST_L
 *   P0.3 LCD_SDA
 *   P0.4 LCD_SCL
 *   P0.5 SCH390D_CS
 *   P0.6 RTCIC_INT_L (input, active low)
 *   P0.7 CH390D_RST
 *
 * Port 1:
 *   P1.0 GPIO_OUT
 *   P1.1 BEEP (active high, digital). Backlight moved to MCU GPIO4 LEDC.
 */
#define YCSM43P_IO_EXP_LCD_CS         0
#define YCSM43P_IO_EXP_TP_RST         1
#define YCSM43P_IO_EXP_LCD_RST        2
#define YCSM43P_IO_EXP_LCD_MOSI       3
#define YCSM43P_IO_EXP_LCD_SCK        4
#define YCSM43P_IO_EXP_CH390_CS       5
#define YCSM43P_IO_EXP_RTC_INT        6
#define YCSM43P_IO_EXP_CH390_RST      7
#define YCSM43P_IO_EXP_GPIO_OUT       8
#define YCSM43P_IO_EXP_BEEP           9

#ifndef YCSM43P_IO_EXPANDER_DEFAULT_ADDR
#define YCSM43P_IO_EXPANDER_DEFAULT_ADDR 0x20
#endif

class YCSM43P_IoExpander
{
public:
 static YCSM43P_IoExpander &instance();

 YCSM43P_IoExpander(const YCSM43P_IoExpander &) = delete;
 YCSM43P_IoExpander &operator=(const YCSM43P_IoExpander &) = delete;

 bool begin(TwoWire *wire = &Wire, uint8_t addr = YCSM43P_IO_EXPANDER_DEFAULT_ADDR);
 bool isReady() const;
 TwoWire *getWire() const;
 std::recursive_mutex &getMutex() const { return _wireMutex; }
 uint8_t getAddress() const;

 bool setPinDir(uint8_t pin, bool isOutput);
 bool setPinLevel(uint8_t pin, uint8_t level);
 int getPinLevel(uint8_t pin);

 bool lcd_cs(uint8_t level) { return setPinLevel(YCSM43P_IO_EXP_LCD_CS, level); }
 bool lcd_sck(uint8_t level) { return setPinLevel(YCSM43P_IO_EXP_LCD_SCK, level); }
 bool lcd_mosi(uint8_t level) { return setPinLevel(YCSM43P_IO_EXP_LCD_MOSI, level); }

 bool setDirMask(uint16_t mask, bool isOutput);
 bool setLevelMask(uint16_t mask, uint8_t level);
 bool getLevelMask(uint16_t mask, uint16_t &outLevels);

 bool lcdResetPulse();
 bool lcdResetSequence();
 bool touchResetPulse();
 bool spiLinesSelftest();

 bool ch390ResetPulse();
 bool ch390CsSet(bool selected);
 bool gpioOutSet(bool high);
 bool beepSet(bool high);
 bool rtcIntActive();

private:
 static constexpr uint8_t REG_INPUT_0  = 0x00;
 static constexpr uint8_t REG_INPUT_1  = 0x01;
 static constexpr uint8_t REG_OUTPUT_0 = 0x02;
 static constexpr uint8_t REG_OUTPUT_1 = 0x03;
 static constexpr uint8_t REG_CONFIG_0 = 0x06;
 static constexpr uint8_t REG_CONFIG_1 = 0x07;

 YCSM43P_IoExpander() = default;

 TwoWire *_wire = &Wire;
 mutable std::recursive_mutex _wireMutex;
 uint8_t _addr = YCSM43P_IO_EXPANDER_DEFAULT_ADDR;
 bool _ready = false;

 uint8_t _dir0 = 0xFF;
 uint8_t _dir1 = 0xFF;
 uint8_t _out0 = 0xFF;
 uint8_t _out1 = 0xFF;

 static constexpr uint16_t pinMask(uint8_t pin)
 {
  return(pin < 16) ? (uint16_t)(1U << pin) : 0;
 }

 bool writeReg8(uint8_t reg, uint8_t val);
 bool readReg8(uint8_t reg, uint8_t &val);
 bool configureDefaultPins();
};

#endif
