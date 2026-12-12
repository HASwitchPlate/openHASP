/* MIT License - for full license information read the LICENSE file in the project folder */

#if defined(ARDUINO) && (TOUCH_DRIVER == 0x1523)
#include <Arduino.h>
#include "ArduinoLog.h"
#include "hasp_conf.h"
#include "touch_driver_axs15231b.h"

#include <Wire.h>

#include "touch_driver.h" // base class

#include "../../hasp/hasp.h" // for hasp_sleep_state
extern uint8_t hasp_sleep_state;

#ifndef I2C_TOUCH_ADDRESS
#define I2C_TOUCH_ADDRESS 0x3B
#endif

#ifndef I2C_TOUCH_FREQUENCY
#define I2C_TOUCH_FREQUENCY 400000
#endif

// Native (portrait) size of the panel. LVGL rotates the touch points together with the display.
#ifndef TOUCH_AXS_WIDTH
#define TOUCH_AXS_WIDTH 320
#endif
#ifndef TOUCH_AXS_HEIGHT
#define TOUCH_AXS_HEIGHT 480
#endif

// Reads the first touch point. Returns true while the screen is touched.
static bool axs15231b_read_point(uint16_t* x, uint16_t* y)
{
    static const uint8_t read_cmd[11] = {0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00};
    uint8_t d[8];

    Wire.beginTransmission(I2C_TOUCH_ADDRESS);
    Wire.write(read_cmd, sizeof(read_cmd));
    if(Wire.endTransmission() != 0) return false;
    if(Wire.requestFrom((uint8_t)I2C_TOUCH_ADDRESS, (uint8_t)sizeof(d)) != sizeof(d)) return false;
    for(uint8_t i = 0; i < sizeof(d); i++) d[i] = Wire.read();

    uint8_t points = d[1];
    if(points == 0 || points > 5) return false;

    *x = ((d[2] & 0x0F) << 8) | d[3];
    *y = ((d[4] & 0x0F) << 8) | d[5];
    return true;
}

namespace dev {

IRAM_ATTR bool TouchAxs15231b::read(lv_indev_drv_t* indev_driver, lv_indev_data_t* data)
{
    static bool was_touched = false;
    uint16_t rx, ry;

    if(axs15231b_read_point(&rx, &ry)) {
        if(hasp_sleep_state != HASP_SLEEP_OFF) hasp_update_sleep_state(); // update Idle

        int32_t x = rx, y = ry;
#ifdef TOUCH_AXS_MIRROR_X
        x = TOUCH_AXS_WIDTH - 1 - x;
#endif
#ifdef TOUCH_AXS_MIRROR_Y
        y = TOUCH_AXS_HEIGHT - 1 - y;
#endif
        if(x < 0) x = 0;
        if(y < 0) y = 0;
        if(x > TOUCH_AXS_WIDTH - 1) x = TOUCH_AXS_WIDTH - 1;
        if(y > TOUCH_AXS_HEIGHT - 1) y = TOUCH_AXS_HEIGHT - 1;

#ifdef HASP_TOUCH_AXS_DEBUG
        if(!was_touched) LOG_INFO(TAG_DRVR, F("AXS15231B touch raw %d,%d -> panel %d,%d"), rx, ry, x, y);
#endif
        was_touched   = true;
        data->point.x = x;
        data->point.y = y;
        data->state   = LV_INDEV_STATE_PR;
        hasp_set_sleep_offset(0); // Reset the offset
    } else {
        was_touched = false;
        data->state = LV_INDEV_STATE_REL;
    }

    /*Return `false` because we are not buffering and no more data to read*/
    return false;
}

void TouchAxs15231b::init(int w, int h)
{
    Wire.begin(TOUCH_SDA, TOUCH_SCL, (uint32_t)I2C_TOUCH_FREQUENCY);

    Wire.beginTransmission(I2C_TOUCH_ADDRESS);
    if(Wire.endTransmission() == 0) {
        LOG_INFO(TAG_DRVR, F("AXS15231B %s (%dx%d)"), D_SERVICE_STARTED, TOUCH_AXS_WIDTH, TOUCH_AXS_HEIGHT);
    } else {
        LOG_WARNING(TAG_DRVR, F("AXS15231B %s"), D_SERVICE_START_FAILED);
    }
}

} // namespace dev

dev::TouchAxs15231b haspTouch;

#endif // ARDUINO
