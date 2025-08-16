
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define T_TOGGLE 1000

int main()
{
    const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
    const struct gpio_dt_spec sw = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);

    if (!gpio_is_ready_dt(&led)) {
        printf("LED is not ready.\n");
        return -1;
    }

    if (!gpio_is_ready_dt(&sw)) {
        printf("Switch is not ready.\n");
        return -1;
    }


    int ret;
    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printf("LED gpio configuration failed.\n");
        return -1;
    }
    ret = gpio_pin_configure_dt(&sw, GPIO_INPUT);
    if (ret < 0) {
        printf("Switch gpio configuration failed.\n");
        return -1;
    }

    uint32_t t_last_toggle = k_uptime_get_32();
    while (1) {
        int sw_val = gpio_pin_get_dt(&sw);
        int led_val = 0;
        if (sw_val) {
            uint32_t now = k_uptime_get_32();
            if (now - t_last_toggle > T_TOGGLE) {
                t_last_toggle = now;
                gpio_pin_toggle_dt(&led);
            }
        } else {
            gpio_pin_set_dt(&led, led_val);
        }
        k_msleep(10);
    }

    return 0;

}
