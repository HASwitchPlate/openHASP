/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#pragma once
#ifdef YCSM43P

#include "Arduino_DataBus.h"

class YCSM43PI_DataBus : public Arduino_DataBus
{
public:
  YCSM43PI_DataBus() {};

  bool begin(int32_t speed = GFX_NOT_DEFINED, int8_t dataMode = GFX_NOT_DEFINED) override;
  void beginWrite() override;
  void endWrite() override;
  void writeCommand(uint8_t) override;
  void writeCommand16(uint16_t) override {};
  void writeCommandBytes(uint8_t *data, uint32_t len) override {};
  void write(uint8_t) override;
  void write16(uint16_t) override {};
  void writeRepeat(uint16_t p, uint32_t len) override {};
  void writeBytes(uint8_t *data, uint32_t len) override {};
  void writePixels(uint16_t *data, uint32_t len) override {};
};

#endif
