/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#ifdef YCSM43P
#include "YCSM43PI_DataBus.h"
#include "YCSM43P_IoExpander.h"

bool YCSM43PI_DataBus::begin(int32_t, int8_t)
{
 return YCSM43P_IoExpander::instance().isReady();
}

void YCSM43PI_DataBus::beginWrite()
{
 YCSM43P_IoExpander::instance().lcd_cs(0);
}

void YCSM43PI_DataBus::endWrite()
{
 YCSM43P_IoExpander::instance().lcd_cs(1);
}

void YCSM43PI_DataBus::writeCommand(uint8_t c)
{
 // D/C bit, command
 YCSM43P_IoExpander::instance().lcd_mosi(0);
 YCSM43P_IoExpander::instance().lcd_sck(0);
 YCSM43P_IoExpander::instance().lcd_sck(1);

 uint8_t bit = 0x80;
 while(bit) {
  YCSM43P_IoExpander::instance().lcd_mosi((c & bit));
  YCSM43P_IoExpander::instance().lcd_sck(0);
  bit >>= 1;
  YCSM43P_IoExpander::instance().lcd_sck(1);
 }
}


void YCSM43PI_DataBus::write(uint8_t d)
{
 // D/C bit, data
 YCSM43P_IoExpander::instance().lcd_mosi(1);
 YCSM43P_IoExpander::instance().lcd_sck(0);
 YCSM43P_IoExpander::instance().lcd_sck(1);

 uint8_t bit = 0x80;
 while(bit) {
  YCSM43P_IoExpander::instance().lcd_mosi((d & bit));
  YCSM43P_IoExpander::instance().lcd_sck(0);
  bit >>= 1;
  YCSM43P_IoExpander::instance().lcd_sck(1);
 }
}
#endif
