#ifndef SOFT_I2C_H
#define SOFT_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void softI2C_init(void);
bool softI2C_start(void);
bool softI2C_stop(void);
bool softI2C_write_byte(uint8_t data);
uint8_t softI2C_read_byte(bool send_ack);
int softI2C_write_blocking(uint8_t addr7, const uint8_t *src, size_t len, bool nostop);
int softI2C_read_blocking(uint8_t addr7, uint8_t *dst, size_t len, bool nostop);

bool softI2C_check(uint8_t address);

#endif
