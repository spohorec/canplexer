#pragma once

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>

int output_ctrl_setup(void);
int output_ctrl_set_output(uint8_t output_num, uint8_t output_setting);
