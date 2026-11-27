#include "soft_i2c.h"

#include <stdio.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

// Mapowanie fizycznych pinów Pico na numery GPIO RP2040:
#define I2C_SCL_PIN         22
#define I2C_SDA_PIN         28

// Półokres zegara w mikrosekundach (~5 us daje ok. 100 kHz Standard Mode)
#define I2C_HALF_PERIOD_US  5
#define I2C_TIMEOUT_US      1000

// Emulacja open-drain:
// Stan wysoki = wejście (Hi-Z, linię podciąga rezystor pull-up)
// Stan niski  = wyjście wysterowane na 0

static inline bool scl_high(void) {
    gpio_set_dir(I2C_SCL_PIN, GPIO_IN);
    uint32_t timeout = I2C_TIMEOUT_US;
    // Obsługa clock stretchingu przez urządzenie slave
    while (!gpio_get(I2C_SCL_PIN)) {
        if (--timeout == 0) {
            return false; // Błąd: linia SCL zablokowana w stanie niskim
        }
        sleep_us(1);
    }
    sleep_us(I2C_HALF_PERIOD_US);
    return true;
}

static inline void scl_low(void) {
    gpio_put(I2C_SCL_PIN, 0);
    gpio_set_dir(I2C_SCL_PIN, GPIO_OUT);
    sleep_us(I2C_HALF_PERIOD_US);
}

static inline void sda_high(void) {
    gpio_set_dir(I2C_SDA_PIN, GPIO_IN);
}

static inline void sda_low(void) {
    gpio_put(I2C_SDA_PIN, 0);
    gpio_set_dir(I2C_SDA_PIN, GPIO_OUT);
}

void softI2C_init(void) {
    gpio_init(I2C_SCL_PIN);
    gpio_init(I2C_SDA_PIN);

    // Wewnętrzne pull-upy jako zabezpieczenie (nie zastępują zewnętrznych 4.7k)
    gpio_pull_up(I2C_SCL_PIN);
    gpio_pull_up(I2C_SDA_PIN);

    // Zwolnienie obu linii (stan spoczynkowy magistrali: SCL=1, SDA=1)
    sda_high();
    scl_high();
}

bool softI2C_start(void) {
    sda_high();
    if (!scl_high()) return false;
    sda_low();
    sleep_us(I2C_HALF_PERIOD_US);
    scl_low();
    return true;
}

bool softI2C_stop(void) {
    sda_low();
    sleep_us(I2C_HALF_PERIOD_US);
    if (!scl_high()) return false;
    sda_high();
    sleep_us(I2C_HALF_PERIOD_US);
    return true;
}

// Zwraca true, jeśli slave odpowiedział ACK (0)
bool softI2C_write_byte(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        if ((data >> i) & 0x01) {
            sda_high();
        } else {
            sda_low();
        }
        sleep_us(1); // Czas ustalania danych (t_SU;DAT)
        if (!scl_high()) return false;
        scl_low();
    }

    // 9. takt zegara: odczyt bitu ACK/NACK od slave'a
    sda_high();
    sleep_us(1);
    if (!scl_high()) return false;
    bool ack = !gpio_get(I2C_SDA_PIN);
    scl_low();

    return ack;
}

uint8_t softI2C_read_byte(bool send_ack) {
    uint8_t data = 0;
    sda_high(); // Zwolnienie SDA, slave wystawia dane

    for (int i = 7; i >= 0; i--) {
        sleep_us(1);
        if (!scl_high()) return 0xFF;
        if (gpio_get(I2C_SDA_PIN)) {
            data |= (1u << i);
        }
        scl_low();
    }

    // 9. takt zegara: master wysyła ACK (0) lub NACK (1)
    if (send_ack) {
        sda_low();
    } else {
        sda_high();
    }
    sleep_us(1);
    if (!scl_high()) return 0xFF;
    scl_low();
    sda_high();

    return data;
}

// Funkcja wysokiego poziomu: zapis bufora pod 7-bitowy adres I2C
int softI2C_write_blocking(uint8_t addr7, const uint8_t *src, size_t len, bool nostop) {
    if (!softI2C_start()) return -1;

    if (!softI2C_write_byte((addr7 << 1) | 0x00)) {
        softI2C_stop();
        return -1; // Brak ACK na adres
    }

    for (size_t i = 0; i < len; i++) {
        if (!softI2C_write_byte(src[i])) {
            softI2C_stop();
            return -1; // Brak ACK na bajt danych
        }
    }

    if (!nostop) {
        softI2C_stop();
    }
    return (int)len;
}

// Funkcja wysokiego poziomu: odczyt bufora spod 7-bitowego adresu I2C
int softI2C_read_blocking(uint8_t addr7, uint8_t *dst, size_t len, bool nostop) {
    if (!softI2C_start()) return -1;

    if (!softI2C_write_byte((addr7 << 1) | 0x01)) {
        softI2C_stop();
        return -1; // Brak ACK na adres
    }

    for (size_t i = 0; i < len; i++) {
        bool send_ack = (i < len - 1); // NACK po ostatnim bajcie
        dst[i] = softI2C_read_byte(send_ack);
    }

    if (!nostop) {
        softI2C_stop();
    }
    return (int)len;
}

bool softI2C_check(uint8_t address){
    if (!softI2C_start()) {
        return false;
    }
    bool ack = softI2C_write_byte((uint8_t)(address << 1));
    softI2C_stop();
    return ack;
}
