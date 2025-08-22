#pragma once

#include <stdint.h>
#include <stddef.h>

#include <zephyr/kernel.h>

int serial_setup(void);
int serial_write(uint8_t *buf, size_t len);
int serial_read(uint8_t *buf, size_t len, k_timeout_t timeout);
