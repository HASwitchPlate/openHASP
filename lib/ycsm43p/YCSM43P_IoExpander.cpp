/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#ifdef YCSM43P
#include "YCSM43P_IoExpander.h"

YCSM43P_IoExpander &YCSM43P_IoExpander::instance()
{
 static YCSM43P_IoExpander s_instance;
 return s_instance;
}

bool YCSM43P_IoExpander::isReady() const
{
 return _ready;
}

TwoWire *YCSM43P_IoExpander::getWire() const
{
 return _wire;
}

uint8_t YCSM43P_IoExpander::getAddress() const
{
 return _addr;
}

bool YCSM43P_IoExpander::writeReg8(uint8_t reg, uint8_t val)
{
 if(!_wire) {
  return false;
 }

 std::lock_guard<std::recursive_mutex> lock(_wireMutex);

 _wire->beginTransmission(_addr);
 _wire->write(reg);
 _wire->write(val);
 return(_wire->endTransmission(true) == 0);
}

bool YCSM43P_IoExpander::readReg8(uint8_t reg, uint8_t &val)
{
 if(!_wire) {
  return false;
 }

 std::lock_guard<std::recursive_mutex> lock(_wireMutex);

 _wire->beginTransmission(_addr);
 _wire->write(reg);
 if(_wire->endTransmission(false) != 0) {
  return false;
 }
 size_t got = _wire->requestFrom(_addr, (size_t)1, (bool)true);
 if(got != 1 || _wire->available() < 1) {
  return false;
 }
 val = (uint8_t)_wire->read();
 return true;
}

bool YCSM43P_IoExpander::begin(TwoWire *wire, uint8_t addr)
{
 _ready = false;
 _wire = wire ? wire : &Wire;
 _addr = addr;

 if(_addr < 0x20 || _addr > 0x27) {
  log_w("Expander addr 0x%02X outside 0x20..0x27", _addr);
 }

 if(!_wire) {
  return false;
 }

 std::lock_guard<std::recursive_mutex> lock(_wireMutex);

 _wire->beginTransmission(_addr);
 if(_wire->endTransmission(true) != 0) {
  log_e("NCA9555 not found at 0x%02X", _addr);
  return false;
 }

 readReg8(REG_CONFIG_0, _dir0);
 readReg8(REG_CONFIG_1, _dir1);
 readReg8(REG_OUTPUT_0, _out0);
 readReg8(REG_OUTPUT_1, _out1);

 if(!configureDefaultPins()) {
  return false;
 }

 _ready = true;
 return true;
}

bool YCSM43P_IoExpander::configureDefaultPins()
{
 const uint16_t outputs = (uint16_t)(pinMask(YCSM43P_IO_EXP_LCD_CS) |
                                   pinMask(YCSM43P_IO_EXP_TP_RST) |
                                   pinMask(YCSM43P_IO_EXP_LCD_RST) |
                                   pinMask(YCSM43P_IO_EXP_LCD_MOSI) |
                                   pinMask(YCSM43P_IO_EXP_LCD_SCK) |
                                   pinMask(YCSM43P_IO_EXP_CH390_CS) |
                                   pinMask(YCSM43P_IO_EXP_CH390_RST) |
                                   pinMask(YCSM43P_IO_EXP_GPIO_OUT));

 if(!setDirMask(outputs, true)) {
  return false;
 }

 if(!setDirMask(pinMask(YCSM43P_IO_EXP_RTC_INT), false)) {
  return false;
 }

 const uint16_t highPins = (uint16_t)(pinMask(YCSM43P_IO_EXP_LCD_CS) |
                                    pinMask(YCSM43P_IO_EXP_CH390_CS) |
                                    pinMask(YCSM43P_IO_EXP_CH390_RST) |
                                    pinMask(YCSM43P_IO_EXP_LCD_RST) |
                                    pinMask(YCSM43P_IO_EXP_TP_RST));

 if(highPins != 0 && !setLevelMask(highPins, 1)) {
  return false;
 }

 uint16_t rb = 0;
 if(getLevelMask(highPins, rb)) {
  if((rb & highPins) != highPins) {
   log_w("Idle readback mismatch: rb=0x%04X expect=0x%04X", rb, highPins);
  }
 }

 return true;
}

bool YCSM43P_IoExpander::setPinDir(uint8_t pin, bool isOutput)
{
 if(!_ready) {
  return false;
 }
 return setDirMask(pinMask(pin), isOutput);
}

bool YCSM43P_IoExpander::setPinLevel(uint8_t pin, uint8_t level)
{
 if(!_ready) {
  return false;
 }
 return setLevelMask(pinMask(pin), level);
}

int YCSM43P_IoExpander::getPinLevel(uint8_t pin)
{
 if(!_ready) {
  return 0;
 }

 uint16_t mask = pinMask(pin);
 uint16_t levels = 0;

 if(mask == 0 || !getLevelMask(mask, levels)) {
  return 0;
 }

 return((levels & mask) != 0) ? 1 : 0;
}

bool YCSM43P_IoExpander::setDirMask(uint16_t mask, bool isOutput)
{
 uint8_t m0 = (uint8_t)(mask & 0xFF);
 uint8_t m1 = (uint8_t)((mask >> 8) & 0xFF);

 // REG 0
 if(m0 != 0) {
  uint8_t next0 = isOutput ? (uint8_t)(_dir0 & ~m0) : (uint8_t)(_dir0 | m0);
  if(next0 != _dir0) {
   if(!writeReg8(REG_CONFIG_0, next0)) {
    return false;
   }
   _dir0 = next0;
  }
 }

 // REG 1
 if(m1 != 0) {
  uint8_t next1 = isOutput ? (uint8_t)(_dir1 & ~m1) : (uint8_t)(_dir1 | m1);
  if(next1 != _dir1) {
   if(!writeReg8(REG_CONFIG_1, next1)) {
    return false;
   }
   _dir1 = next1;
  }
 }

 return true;
}

bool YCSM43P_IoExpander::setLevelMask(uint16_t mask, uint8_t level)
{
 uint8_t m0 = (uint8_t)(mask & 0xFF);
 uint8_t m1 = (uint8_t)((mask >> 8) & 0xFF);

 // REG 0
 if(m0 != 0) {
  uint8_t next0 = (level != 0) ? (uint8_t)(_out0 | m0) : (uint8_t)(_out0 & ~m0);
  if(next0 != _out0) {
   if(!writeReg8(REG_OUTPUT_0, next0)) {
    return false;
   }
   _out0 = next0;
  }
 }

 // REG 1
 if(m1 != 0) {
  uint8_t next1 = (level != 0) ? (uint8_t)(_out1 | m1) : (uint8_t)(_out1 & ~m1);
  if(next1 != _out1) {
   if(!writeReg8(REG_OUTPUT_1, next1)) {
    return false;
   }
   _out1 = next1;
  }
 }

 return true;
}

bool YCSM43P_IoExpander::getLevelMask(uint16_t mask, uint16_t &outLevels)
{
 uint8_t m0 = (uint8_t)(mask & 0xFF);
 uint8_t m1 = (uint8_t)((mask >> 8) & 0xFF);
 uint8_t in0 = 0;
 uint8_t in1 = 0;

 // REG 0
 if(m0 != 0) {
  if(!readReg8(REG_INPUT_0, in0)) {
   return false;
  }
 }

 // REG 1
 if(m1 != 0) {
  if(!readReg8(REG_INPUT_1, in1)) {
   return false;
  }
 }

 outLevels = (uint16_t)((((uint16_t)in1 << 8) | (uint16_t)in0) & mask);
 return true;
}

bool YCSM43P_IoExpander::lcdResetPulse()
{
 if(!_ready) {
  return false;
 }

 const uint16_t rstPins = (uint16_t)(pinMask(YCSM43P_IO_EXP_LCD_RST) | pinMask(YCSM43P_IO_EXP_TP_RST));
 if(!setLevelMask(rstPins, 0)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(20));
 if(!setLevelMask(rstPins, 1)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(120));
 return true;
}

bool YCSM43P_IoExpander::lcdResetSequence()
{
 if(!lcdResetPulse() || !_ready) {
  return false;
 }

 const uint16_t tpMask = pinMask(YCSM43P_IO_EXP_TP_RST);
 if(!setLevelMask(tpMask, 0)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(20));

 if(!setLevelMask(tpMask, 1)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(50));
 return true;
}

bool YCSM43P_IoExpander::touchResetPulse()
{
 if(!_ready) {
  return false;
 }

 const uint16_t tpMask = pinMask(YCSM43P_IO_EXP_TP_RST);

 if(!setLevelMask(tpMask, 0)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(10));

 if(!setLevelMask(tpMask, 1)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(50));
 return true;
}

bool YCSM43P_IoExpander::spiLinesSelftest()
{
 if(!_ready) {
  return false;
 }

 const uint16_t csMask  = pinMask(YCSM43P_IO_EXP_LCD_CS);
 const uint16_t sclMask = pinMask(YCSM43P_IO_EXP_LCD_SCK);
 const uint16_t sdaMask = pinMask(YCSM43P_IO_EXP_LCD_MOSI);
 const uint16_t lines   = (uint16_t)(csMask | sclMask | sdaMask);

 if(!setDirMask(lines, true)) {
  return false;
 }

 bool ok = true;
 for(int phase = 0; phase < 2; phase++) {
  const uint8_t level = (phase == 0) ? 0 : 1;

  if(!setLevelMask(lines, level)) {
   return false;
  }
  esp_rom_delay_us(50);

  uint16_t rb = 0;
  if(!getLevelMask(lines, rb)) {
   return false;
  }

  const int cs  = ((rb & csMask) != 0) ? 1 : 0;
  const int scl = ((rb & sclMask) != 0) ? 1 : 0;
  const int sda = ((rb & sdaMask) != 0) ? 1 : 0;
  const bool match = (cs == level) && (scl == level) && (sda == level);
  ok = ok && match;

  log_i("SPI selftest drive=%d read CS(P0.0)=%d SCL(P0.4)=%d SDA(P0.3)=%d %s",
        level, cs, scl, sda, match ? "OK" : "MISMATCH!");
 }

 if(!ok) {
  log_e("SPI lines mismatch: check NCA9555 P0.0/P0.3/P0.4 wiring to ST7701");
 }

 if(!setLevelMask(csMask, 1)) {
  return false;
 }

 if(!setLevelMask((uint16_t)(sclMask | sdaMask), 0)) {
  return false;
 }

 return ok;
}

bool YCSM43P_IoExpander::ch390ResetPulse()
{
 if(!_ready) {
  return false;
 }

 const uint16_t rstMask = pinMask(YCSM43P_IO_EXP_CH390_RST);
 if(!setLevelMask(rstMask, 0)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(20));

 if(!setLevelMask(rstMask, 1)) {
  return false;
 }

 vTaskDelay(pdMS_TO_TICKS(50));
 return true;
}

bool YCSM43P_IoExpander::ch390CsSet(bool selected)
{
 if(!_ready) {
  return false;
 }

 return setLevelMask(pinMask(YCSM43P_IO_EXP_CH390_CS), selected ? 0 : 1);
}

bool YCSM43P_IoExpander::gpioOutSet(bool high)
{
 if(!_ready) {
  return false;
 }

 return setLevelMask(pinMask(YCSM43P_IO_EXP_GPIO_OUT), high ? 1 : 0);
}

bool YCSM43P_IoExpander::beepSet(bool high)
{
 if(!_ready) {
  return false;
 }

 const uint16_t beepMask = pinMask(YCSM43P_IO_EXP_BEEP);
 setDirMask(beepMask, true);
 return setLevelMask(beepMask, high ? 1 : 0);
}

bool YCSM43P_IoExpander::rtcIntActive()
{
 if(!_ready) {
  return false;
 }

 const uint16_t rtcMask = pinMask(YCSM43P_IO_EXP_RTC_INT);
 uint16_t levels = 0;

 if(!getLevelMask(rtcMask, levels)) {
  return false;
 }

 return((levels & rtcMask) == 0);
}

#endif
