
#include "serial.h"

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>


#define MSG_SIZE 2
static char rx_buf[MSG_SIZE];
static size_t rx_buf_pos;

static const struct device *const uart_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_shell_uart));
K_MSGQ_DEFINE(uart_msgq, MSG_SIZE, 10, 4); //TODO last arg is alignment --- look at CIA code?


static void serial_cb(const struct device *dev, void *data)
{
    uint8_t c;
    if (!uart_irq_update(uart_dev)) { //TODO what is this?
        return;
    }
    if (!uart_irq_rx_ready(uart_dev)) {
        return;
    }

    // read fifo
    while (uart_fifo_read(uart_dev, &c, 1) == 1) {
        if (rx_buf_pos < MSG_SIZE) {
            rx_buf[rx_buf_pos] = c;
            rx_buf_pos++;
        } else {
            break;
        }
    }

    if (rx_buf_pos == MSG_SIZE) {
        // complete message received, put it in the queue
        k_msgq_put(&uart_msgq, rx_buf, K_NO_WAIT);
        rx_buf_pos = 0; // reset for next message
    }
}

int serial_setup(void) {
    int ret;
    if (!device_is_ready(uart_dev)) {
        printf("UART device not ready!");
        return -1;
    }

    ret = uart_irq_callback_user_data_set(uart_dev, serial_cb, NULL);
    if (ret < 0) {
        printf("Initialization failed1.");
        return -1;
    }

    uart_irq_rx_enable(uart_dev); //TODO return val?
    return 0;
}


int serial_write(uint8_t *buf, size_t len)
{
    for (int i=0; i<len; i++) {
        uart_poll_out(uart_dev, buf[i]);
    }
    //return uart_tx(uart_dev, buf, len, 1000);
    return 0;

}

int serial_read(uint8_t *buf, size_t len, k_timeout_t timeout)
{
    if (len < MSG_SIZE) {
        return -ENOBUFS;
    }
    return k_msgq_get(&uart_msgq, buf, timeout);
}
