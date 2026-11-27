#include "cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <pico/stdio.h>
#include <pico/stdlib.h>
#include <tusb.h>
#include <hardware/structs/usb.h>
#include <string.h>

#include "bprobe.h"
#include "i2c.h"
#include "mcp23017.h"

#define RX_BUFFER_SIZE 128
#define TX_BUFFER_SIZE 1024
#define TX_BUFFER_LINES 8

typedef struct {
    char buffer[RX_BUFFER_SIZE];
    size_t head;
    size_t tail;
    bool ready;
} rx_buffer_t;

typedef struct {
    char buffer[TX_BUFFER_LINES][TX_BUFFER_SIZE];
    uint head[TX_BUFFER_LINES];
    uint line;
    uint readyMask;
} tx_buffer_t;

static rx_buffer_t rx = {
    .buffer = {0},
    .head = 0,
    .tail = 0,
    .ready = false
};

static tx_buffer_t tx = {
    .buffer = {0},
    .head = 0,
    .readyMask = 0
};

static char sendBuffer[128];

static uint samplesNumber = 64;
static uint channelMask = 0x000;
static uint sampleDelay = -1000;
static repeating_timer_t sampleTimer;

static bool sample_callback(__unused repeating_timer_t *timer){
    BProbe_reads_t reads[12];
    BProbe_multipleReadAverage(channelMask, reads, samplesNumber);
    tx.head[tx.line] = BProbe_multipleFStream(channelMask, reads, tx.buffer[tx.line]);
    tx.readyMask |= 1 << tx.line;
    tx.line = (tx.line + 1) % TX_BUFFER_LINES;
    return true;
}


static inline char* nextToken(){
    return strtok(NULL, " \t");
}

void tud_cdc_rx_cb(__unused uint8_t itf){
    if (rx.ready) return;

    uint32_t available = tud_cdc_available();
    rx.head += tud_cdc_read(rx.buffer + rx.head, available);
    rx.buffer[rx.head] = '\0';

    char c = rx.buffer[rx.head - 1];
    if (c == '\n' || c == '\r'){
        rx.ready = true;
    }
}

static void CLI_printHelp(void) {
    printf(
        "\n=== BProbe CLI Manual ===\n"
        "Commands:\n"
        "  on <side> <ch|all>   Enable sensor channel(s)\n"
        "  off <side> <ch|all>  Disable sensor channel(s)\n"
        "       <side>               'a' or 'b'\n"
        "       <ch>                 Channel index: 0..5\n"
        "       all                  All 6 channels on the selected side\n"
        "  start <period> <num> Start periodic sampling.\n"
        "       <period>            in ms, delay between, take measurements\n"
        "                           Default: 1000\n"
        "                           Don't check if it possible\n"
        "       <num>            number of sample to averaged\n"
        "                           Default: 64\n"
        "  stop                 Stop periodic sampling\n"
        "  read                 Trigger single averaged read and print CSV\n"
        "  scan                 Scan all 12 I2C buses for connected sensors\n"
        "  help                 Show this manual\n"
        "\n"
        "Examples:\n"
        "  on a 0               Enable channel 0 on side A\n"
        "  on b all             Enable all channels on side B\n"
        "  off a 2              Disable channel 2 on side A\n"
    );
}

static inline int getChannel(char side, uint channelIndex){
    uint sideIndex = (side == 'a') ? 0 : 1;
    return channelIndex * 2 + sideIndex;
}

static inline int enableChannel(bool enable){
    char *token = nextToken();
    if (!token) {return -1;}
    char side = token[0];

    token = nextToken();
    if (!token) {return -1;}
    if (nextToken()) {return -2; }
    if (strncmp(token, "all", 3) != 0){
        uint channelIndex = atoi(token);
        if (side == 'a'){
            mcp23017_put(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_A, channelIndex, enable);
        } else {
            mcp23017_put(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_B, 7 - channelIndex, enable);
        }
        int index = getChannel(side, channelIndex);
        if (index < 0) { return index; }

        if (enable) {
            channelMask |= (1 << index) & 0xFFF;
        } else {
            channelMask &= (~(1 << index)) & 0xFFF;
        }
    } else {
        uint mask;
        if (side == 'a') {
            mcp23017_write_port(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_A,  enable ? 0x3F : 0x00);
            mask = 0b010101010101;
        } else {
            mcp23017_write_port(MCP23017_DEFAULT_ADDRESS, MCP23017_PORT_B, enable ? 0xFC : 0x00);
            mask = 0b101010101010;
        }
        if (enable){
            channelMask |= mask;
        } else {
            channelMask &= ~mask;
        }
    }

    return 0;
}

static inline int CLI_parser(){
    char *token = strtok(rx.buffer, " \t");

    if (strncmp(token, "on", 2) == 0) {
        return enableChannel(1);
    } else if (strncmp(token, "off", 3) == 0) {
        return enableChannel(0);
    } else if (strncmp(token, "set", 3) == 0) {

    } else if (strncmp(token, "get", 3) == 0) {

    } else if (strncmp(token, "start", 5) == 0) {
        token = nextToken();
        if (token) {
            sampleDelay = -1 * atoi(token);
        }

        token = nextToken();
        if (token) {
            samplesNumber = atoi(token);
        }

        add_repeating_timer_ms(sampleDelay, sample_callback, NULL, &sampleTimer);
        printf("START\n");
    } else if (strncmp(token, "stop", 4) == 0) {
        cancel_repeating_timer(&sampleTimer);
        printf("STOP\n");
    } else if (strncmp(token, "read", 4) == 0){
        BProbe_reads_t reads[12];
        BProbe_multipleReadAverage(channelMask, reads, samplesNumber);
        BProbe_multiplePrint(channelMask, reads);
    } else if (strncmp(token, "scan", 4) == 0) {
        uint deviceCounter = 0;
        for (uint i = 0 ; i < 12; i++){
            deviceCounter += I2C_scan(i);
        }
        printf("Find %i devices at all\n", deviceCounter);
    } else if (strncmp(token, "help", 4) == 0) {
        CLI_printHelp();
    } else {
        return -1;
    }

    return 0;
}

void CLI_execute(){
    if (!rx.ready) return;
    // printf("Read line: %s\n", rx.buffer);

    for (uint i = 0; i < rx.head; i++){
        if (rx.buffer[i] >= 'A' && rx.buffer[i] <= 'Z'){
            rx.buffer[i] = rx.buffer[i] - 'A' + 'a';
        }
    }

    uint status = CLI_parser();
    if (status == -2){
        printf("Invalid arguments\n");
    } else if (status < 0) {
        printf("Invalid command\n");
    }


    rx.head = 0;
    rx.ready = false;
    if (tud_cdc_available()){
        tud_cdc_rx_cb(0);
    }
}

void CLI_sendData(void) {
    if (!tx.readyMask) { return; }

    for (uint line = 0; line < TX_BUFFER_LINES; line++) {
        if (tx.readyMask & (1 << line)) {
            uint len = tx.head[line];
            uint sent = 0;

            while (sent < len) {
                uint avail = tud_cdc_write_available();
                if (avail > 0) {
                    uint chunk = len - sent;
                    if (chunk > avail) { chunk = avail; }
                    sent += tud_cdc_write(&tx.buffer[line][sent], chunk);
                }
                tud_cdc_write_flush();
            }

            uint32_t status = save_and_disable_interrupts();
            tx.readyMask &= ~(1u << line);
            restore_interrupts(status);
        }
    }
}
