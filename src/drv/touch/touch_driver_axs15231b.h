/* MIT License - for full license information read the LICENSE file in the project folder */

#ifndef HASP_AXS15231B_TOUCH_DRIVER_H
#define HASP_AXS15231B_TOUCH_DRIVER_H

#ifdef ARDUINO
#include "lvgl.h"
#include "touch_driver.h"

namespace dev {

// Capacitive touch controller built into the AXS15231B (Guition JC3248W535), I2C address 0x3B
class TouchAxs15231b : public BaseTouch {
  public:
    IRAM_ATTR bool read(lv_indev_drv_t* indev_driver, lv_indev_data_t* data);
    void init(int w, int h);
    const char* get_touch_model()
    {
        return "AXS15231B";
    }
};

} // namespace dev

using dev::TouchAxs15231b;
extern dev::TouchAxs15231b haspTouch;

#endif // ARDUINO

#endif // HASP_AXS15231B_TOUCH_DRIVER_H
