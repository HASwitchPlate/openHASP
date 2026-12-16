/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#ifdef YCSM43P

#include "YCSM43PDevice.h"
#include "YCSM43P_IoExpander.h"

void dev::YCSM43PDevice::init()
{
 Wire.begin(TOUCH_SDA, TOUCH_SCL, I2C_TOUCH_FREQUENCY);
 YCSM43P_IoExpander::instance().begin(&Wire);
}

using dev::YCSM43PDevice;
dev::YCSM43PDevice haspDevice;

#endif
