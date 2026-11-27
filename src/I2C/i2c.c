#include "i2c.h"

#include <stdio.h>

uint I2C_scan(uint channel){
    I2C_initChannel(channel);

    uint8_t data = 0;
    uint deviceCounter = 0;
    for (uint address = 1; address < 127; address++){
        int status = i2c_write_blocking(I2C_getChannelInstance(channel), address, &data, 1, false);
        if (status >= 0){
            printf(
                "Device at I2C %s: channel: %c %i, address: 0x%02X\n",
                channel % 2 == 0 ? "i2c0" : "i2c1",
                channel % 2 == 0 ? 'A' : 'B', channel / 2,
                address
            );
            deviceCounter++;
        }

    }
    I2C_deinitChannel(channel);

    if (deviceCounter){
        printf(
            "Device at I2C %s: pins: %i, %i, find %i devices\n",
            channel % 2 == 0 ? "i2c0" : "i2c1",
            channel * 2 + 0, channel * 2 + 1,
            deviceCounter
        );
    }
    return deviceCounter;
}

