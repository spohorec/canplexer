#pragma once

#include <stdint.h>

#include <zephyr/kernel.h>

#define CMD_HELLO_DLC 0
#define CMD_SET_OUTPUTS_DLC 3
#define CAN_MSG_DATA_MAX_LEN 3

enum id_command_code {
    ID_CMD_UNKNOWN = 0U,
    ID_CMD_HELLO,
    ID_CMD_SET_OUTPUTS,
};

typedef struct can_msg_t {
    enum id_command_code cmd_code;
    uint8_t data[CAN_MSG_DATA_MAX_LEN];
} can_msg_t;

int can_setup(void);
int can_transmit(can_msg_t *can_msg);
int can_receive(can_msg_t *can_msg, k_timeout_t timeout);
