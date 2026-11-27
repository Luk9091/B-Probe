#include <stdio.h>
#include <pico/stdio.h>
#include <pico/stdlib.h>
#include <hardware/gpio.h>
#include <hardware/i2c.h>
#include <tusb.h>

#include "cli.h"
#include "bprobe.h"
#include "soft_i2c.h"
#include "mcp23017.h"


#define GPIO_LED    25
#define CHANNEL     1
#define TEST_MASK   ((1 << 1) | (1 << 2))
// #define TEST_MASK   (0x004)

static inline void LED_init(){
    gpio_set_function(GPIO_LED, GPIO_FUNC_SIO);
    gpio_init(GPIO_LED);
    gpio_set_dir(GPIO_LED, GPIO_OUT);
}

static inline void terminal_clear(){
    printf("\033c");
}

repeating_timer_t ledTimer;
bool blinkTimer_callback(__unused repeating_timer_t *timer){
    gpio_put(GPIO_LED, !gpio_get(GPIO_LED));
    return true;
}


int main(){
    stdio_usb_init();
    LED_init();
    softI2C_init();
    mcp23017_init();

    add_repeating_timer_ms (200, blinkTimer_callback, NULL, &ledTimer);
    while(!tud_cdc_connected()){
        sleep_ms(10);
    }
    cancel_repeating_timer(&ledTimer);
    gpio_put(GPIO_LED, 1);

    terminal_clear();
    printf(
        "Hello world!\n"
        "Write `help` to help\n"
        "Don't echo typed characters. Enable soft echo in the terminal to see your input.\n"
        "Make single measure takes 1ms per probe\n"
    );
    BProbe_reads_t probes[12] = {0};

    while(1){
        CLI_execute();
        CLI_sendData();
    }
    return 0;
}
