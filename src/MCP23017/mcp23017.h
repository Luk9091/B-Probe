#ifndef MCP23017_H
#define MCP23017_H

#include <stdbool.h>
#include <stdint.h>

#define MCP23017_DEFAULT_ADDRESS   (0x20)

typedef enum {
    MCP23017_REG_IODIRA   = 0x00, // Kierunek Port A (1 = wejście, 0 = wyjście)
    MCP23017_REG_IODIRB   = 0x01, // Kierunek Port B (1 = wejście, 0 = wyjście)
    MCP23017_REG_IPOLA    = 0x02, // Polaryzacja wejść Port A
    MCP23017_REG_IPOLB    = 0x03, // Polaryzacja wejść Port B
    MCP23017_REG_GPINTENA = 0x04, // Przerwania on-change Port A
    MCP23017_REG_GPINTENB = 0x05, // Przerwania on-change Port B
    MCP23017_REG_DEFVALA  = 0x06, // Wartość domyślna dla przerwań Port A
    MCP23017_REG_DEFVALB  = 0x07, // Wartość domyślna dla przerwań Port B
    MCP23017_REG_INTCONA  = 0x08, // Konfiguracja porównywania przerwań Port A
    MCP23017_REG_INTCONB  = 0x09, // Konfiguracja porównywania przerwań Port B
    MCP23017_REG_IOCON    = 0x0A, // Rejestr konfiguracyjny (lub 0x0B)
    MCP23017_REG_GPPUA    = 0x0C, // Wewnętrzne pull-upy 100k Port A
    MCP23017_REG_GPPUB    = 0x0D, // Wewnętrzne pull-upy 100k Port B
    MCP23017_REG_INTFA    = 0x0E, // Flagi przerwań Port A
    MCP23017_REG_INTFB    = 0x0F, // Flagi przerwań Port B
    MCP23017_REG_INTCAPA  = 0x10, // Stan portu w chwili przerwania Port A
    MCP23017_REG_INTCAPB  = 0x11, // Stan portu w chwili przerwania Port B
    MCP23017_REG_GPIOA    = 0x12, // Stan linii Port A
    MCP23017_REG_GPIOB    = 0x13, // Stan linii Port B
    MCP23017_REG_OLATA    = 0x14, // Zatrzask wyjściowy Port A
    MCP23017_REG_OLATB    = 0x15  // Zatrzask wyjściowy Port B
} mcp23017_reg_t;

#define MCP23017_GPIO_ALL_OUT   (0x00)
#define MCP23017_GPIO_ALL_IN    (0xFF)

typedef enum {
    MCP23017_PORT_A = 0,
    MCP23017_PORT_B = 1
} mcp23017_port_t;

bool mcp23017_write_reg(uint8_t addr7, mcp23017_reg_t reg, uint8_t value);
bool mcp23017_read_reg(uint8_t addr7, mcp23017_reg_t reg, uint8_t *value);
bool mcp23017_set_direction(uint8_t addr7, mcp23017_port_t port, uint8_t dir_mask);
bool mcp23017_write_port(uint8_t addr7, mcp23017_port_t port, uint8_t value);
bool mcp23017_write_both_ports(uint8_t addr7, uint8_t val_a, uint8_t val_b);
bool mcp23017_read_port(uint8_t addr7, mcp23017_port_t port, uint8_t *value);

bool mcp23017_put(uint8_t address, mcp23017_port_t port, uint8_t pin, bool value);


static inline void mcp23017_init(){
    mcp23017_set_direction(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_A, ~0x3F);
    mcp23017_set_direction(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_B, ~0xFC);

    mcp23017_write_both_ports(MCP23017_DEFAULT_ADDRESS, 0x00, 0x00);
}


#endif
