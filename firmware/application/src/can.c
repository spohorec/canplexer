#include "can.h"

#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/can.h>
#include <zephyr/logging/log.h>

const struct device *const can_device = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));

CAN_MSGQ_DEFINE(can_rx_msgq, 2);

int can_setup(void)
{
    int ret;
    const struct can_filter rx_filter = {
        .flags = 0,
        .id = 0,    
        .mask = 0
    };

    if (!device_is_ready(can_device)) {
        printf("Can device is not ready.\n");
        return -1;
    }

    /*
    ret = can_set_mode(can_device, CAN_MODE_LOOPBACK);
    if (ret != 0) {
        printf("Failed to set CAN mode.\n");
        return -1;
    }
*/
    ret = can_start(can_device);
    if (ret != 0) {
        printf("Error starting CAN controller: %d\n", ret);
        return ret;
    }

    ret = can_add_rx_filter_msgq(can_device, &can_rx_msgq, &rx_filter);
    if (ret < 0) {
        printf("Failed to add RX filter (%d).\n", ret);
        return ret;
    }
    return 0;
}

int can_transmit(can_msg_t *can_msg)
{
    int ret;
    struct can_frame frame;
    switch (can_msg->cmd_code)
    {
        case (ID_CMD_HELLO):
        {
            frame.flags = 0;
            frame.id = ID_CMD_HELLO;
            frame.dlc = CMD_HELLO_DLC;
            memcpy(frame.data, can_msg->data, CMD_HELLO_DLC);
            break;
        }
        case (ID_CMD_SET_OUTPUTS):
        {
            frame.flags = 0;
            frame.id = ID_CMD_SET_OUTPUTS;
            frame.dlc = CMD_SET_OUTPUTS_DLC;
            memcpy(frame.data, can_msg->data, CMD_SET_OUTPUTS_DLC);
            break;
        }
        default:
        {
            printf("Unexpected command code received: %d\n", can_msg->cmd_code);
            return -EINVAL;
        }
    }

    ret = can_send(can_device, &frame, K_MSEC(100), NULL, NULL);
    return ret;
}

int can_receive(can_msg_t *can_msg, k_timeout_t timeout)
{
    int ret;
    struct can_frame frame;

    ret = k_msgq_get(&can_rx_msgq, &frame, timeout);
    if (ret != 0) {
        return ret; 
    }

    if (frame.flags & CAN_FRAME_RTR) {
        // ignore    
        printf("Received frame with RTR set. Ignoring...\n");
        return -ENOTSUP;
    }

    switch (frame.id)
    {
        case ID_CMD_HELLO:
        {
            printf("Received msg with id=%d (ID_CMD_HELLO).\n", ID_CMD_HELLO);
            if (frame.dlc != CMD_HELLO_DLC) {
                // unexpected DLC
                printf("Unexpected msg DLC. Expected %d, received %d\n", 0, frame.dlc);
                return -EMSGSIZE;
            }
            can_msg->cmd_code = frame.id;
            memcpy(can_msg->data, frame.data, CMD_HELLO_DLC);
            break;
        }
        case ID_CMD_SET_OUTPUTS:
        {
            printf("Received msg with id=%d (ID_CMD_SET_OUTPUTS).\n", ID_CMD_SET_OUTPUTS);
            if (frame.dlc != CMD_SET_OUTPUTS_DLC) {
                // unexpected DLC
                printf("Unexpected msg DLC. Expected %d, received %d\n", 3, frame.dlc);
                return -EMSGSIZE;
            }
            can_msg->cmd_code = frame.id;
            memcpy(can_msg->data, frame.data, CMD_SET_OUTPUTS_DLC);
            break;
        }
        default:
        {
            // unexpected ID
            printf("Received msg with unexpected id=%d.\n", frame.id);
            return -EINVAL;
        }
    }

    return 0;
}

