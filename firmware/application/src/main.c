
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include "serial.h"
#include "can.h"
#include "output-ctrl.h"
#include "commands.h"
#include "timer.h"

LOG_MODULE_REGISTER(canplexer, CONFIG_LOG_DEFAULT_LEVEL);


const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);
const struct gpio_dt_spec led2 = GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios);

K_EVENT_DEFINE(timer_complete_event);

int gpio_setup(void)
{
    int ret;
    // Just need to set initial state of these GPIOs, so no need for file-scope handle
    const struct gpio_dt_spec tlc59108_nreset = GPIO_DT_SPEC_GET(DT_NODELABEL(tlc59108_nreset), gpios);

    ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printf("LED gpio configuration failed.\n");
        return ret;
    }

    ret = gpio_pin_configure_dt(&led2, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printf("LED gpio configuration failed.\n");
        return ret;
    }

    ret = gpio_pin_configure_dt(&tlc59108_nreset, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printf("TLC59108 reset gpio configuration failed.\n");
        return ret;
    }
    
    return 0;

}

static void timer_complete_cb(void)
{
    k_event_set(&timer_complete_event, 0xFF);
}

int main()
{
    int ret;

    // Setup peripherals
    ret = gpio_setup();
    if (ret != 0) {
        printf("GPIO configuration failed.\n");
        return -1;
    }

    ret = can_setup();
    if (ret != 0) {
        printf("CAN bus configuration failed.\n");
        return -1;
    }

    ret = output_ctrl_setup();
    if (ret != 0) {
        printf("Output control configuration failed.\n");
        return -1;
    }

    ret = serial_setup();
    if (ret != 0) {
        printf("serial configuration failed.\n");
        return -1;
    }

    ret = Timer_Init(&timer_complete_cb);
    if (ret != 0) {
        printf("timer configuration failed.\n");
        return -1;
    }

    uint8_t rxbuf[2];
    uint8_t txbuf[2] = {0,0};
    txbuf[0] = 0x61;
    can_msg_t msg;
    k_event_clear(&timer_complete_event, 0xFF);
    while (1) {
        if (serial_read(rxbuf, 2, K_NO_WAIT) == 0) {
            //gpio_pin_toggle_dt(&led1);           
            ProcessCommand(rxbuf, txbuf);
            ret = serial_write(txbuf, 2);
            printf("response: %x %x\n", txbuf[0], txbuf[1]);
            if (ret != 0) {
                printf("failed to send uart response (%d)", ret);
            }
        }

        // Check for CAN messages
        if (can_receive(&msg, K_NO_WAIT) == 0) {
            printf("received: %d\n", msg.cmd_code);
            if (msg.cmd_code == ID_CMD_HELLO) {
                // TODO retransmit latest setting
                //can_transmit() 
            } else if (msg.cmd_code == ID_CMD_SET_OUTPUTS) {
                PutTimeOnDigits(msg.data[0], false);
            } else {
                printf("unexpected command code\n");
            }
        }

        if (k_event_wait(&timer_complete_event, 0xFF, false, K_NO_WAIT)) {
            k_event_clear(&timer_complete_event, 0xFF);
            gpio_pin_toggle_dt(&led1);           
            PopulateTimerCompleteNotification(txbuf);
            serial_write(txbuf, 2);
        }
        k_msleep(100);
    }    

}
