/* MIT License - Copyright (c) 2026 Ben Suffolk, ben@vanilla.net
   For full license information read the LICENSE file in the project folder */

#pragma once
#ifdef YCSM43P

#include "esp32.h"
#include "Arduino_DataBus.h"

namespace dev
{

class YCSM43PDevice : public Esp32Device
{
 public:
  void init() override;
};

};

extern dev::YCSM43PDevice haspDevice;

#endif
