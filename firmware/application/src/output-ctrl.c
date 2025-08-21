
#include "output-ctrl.h"

#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/led.h>
#include <zephyr/logging/log.h>

const struct device *const outp_devs[] = {
    DEVICE_DT_GET(DT_NODELABEL(tlc59108_0)), 
    DEVICE_DT_GET(DT_NODELABEL(tlc59108_1)),
    DEVICE_DT_GET(DT_NODELABEL(tlc59108_2))
};

uint8_t current_output_settings[3];

int output_ctrl_setup(void)
{
    for (int i=0; i < sizeof(outp_devs)/sizeof(outp_devs[0]); i++) {
        device_init(outp_devs[i]);
        if (!device_is_ready(outp_devs[i])) {
            printf("Output dev %d is not ready.\n", i);
        } else {
            output_ctrl_set_output(i, 0);
        }

    }

    // set all outputs to off
    //
    return 0;
}


int output_ctrl_set_output(uint8_t output_num, uint8_t output_setting)
{
    int ret;
    const struct device *const dev = outp_devs[output_num];

    // Set each channel
    for (int i=0; i < 8; i++) {
        uint8_t is_on = (output_setting >> i) & 0x1;
        if (is_on) {
            ret = led_on(dev, i);
        } else {
            ret = led_off(dev, i);
        }
        if (ret != 0) {
            printf("Failed to set led channel %d (%d)\n", i, ret);
            return -1;
        }
    }

    current_output_settings[output_num] = output_setting;

    return 0;
}
