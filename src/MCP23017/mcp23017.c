#include "mcp23017.h"

#include "soft_i2c.h"

static uint8_t port_a, port_b;

bool mcp23017_write_reg(uint8_t addr7, mcp23017_reg_t reg, uint8_t value) {
    uint8_t buf[2] = { (uint8_t)reg, value };
    return softI2C_write_blocking(addr7, buf, sizeof(buf), false) == sizeof(buf);
}

bool mcp23017_read_reg(uint8_t addr7, mcp23017_reg_t reg, uint8_t *value) {
    if (!value) {
        return false;
    }
    uint8_t reg_addr = (uint8_t)reg;

    // Wysłanie adresu rejestru bez warunku STOP (Repeated Start przy odczycie)
    if (softI2C_write_blocking(addr7, &reg_addr, 1, true) != 1) {
        return false;
    }
    return softI2C_read_blocking(addr7, value, 1, false) == 1;
}

bool mcp23017_set_direction(uint8_t addr7, mcp23017_port_t port, uint8_t dir_mask) {
    mcp23017_reg_t reg = (port == MCP23017_PORT_A) ? MCP23017_REG_IODIRA : MCP23017_REG_IODIRB;
    return mcp23017_write_reg(addr7, reg, dir_mask);
}

bool mcp23017_write_port(uint8_t addr7, mcp23017_port_t port, uint8_t value) {
    mcp23017_reg_t reg = (port == MCP23017_PORT_A) ? MCP23017_REG_OLATA : MCP23017_REG_OLATB;
    return mcp23017_write_reg(addr7, reg, value);
}

bool mcp23017_write_both_ports(uint8_t addr7, uint8_t val_a, uint8_t val_b) {
    // Przy IOCON.SEQOP = 0 adres rejestru automatycznie przeskakuje z OLATA (0x14) na OLATB (0x15)
    uint8_t buf[3] = { (uint8_t)MCP23017_REG_OLATA, val_a, val_b };
    return softI2C_write_blocking(addr7, buf, sizeof(buf), false) == sizeof(buf);
}

bool mcp23017_read_port(uint8_t addr7, mcp23017_port_t port, uint8_t *value) {
    mcp23017_reg_t reg = (port == MCP23017_PORT_A) ? MCP23017_REG_GPIOA : MCP23017_REG_GPIOB;
    return mcp23017_read_reg(addr7, reg, value);
}

bool mcp23017_put(uint8_t address, mcp23017_port_t port, uint8_t pin, bool value){
    uint8_t data = 0;
    mcp23017_read_port(address, port, &data);
    if (value) {
        data |= (1 << pin);
    } else {
        data &= ~(1 << pin);
    }
    return mcp23017_write_port(address, port, data);
}
