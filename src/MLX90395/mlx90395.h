#ifndef MLX90395_H
#define MLX90395_H

#include <stdio.h>
#include "pico/stdlib.h"
#include <errno.h>

#define MLX90395_DEFAULT_ADDRESS    (0x0C)
#define MLX90395_AXIS_Z             (1 << 3)
#define MLX90395_AXIS_Y             (1 << 2)
#define MLX90395_AXIS_X             (1 << 1)
#define MLX90395_AXIS_T             (1 << 0)
#define MLX90395_AXIS_ALL           (MLX90395_AXIS_Z | MLX90395_AXIS_Y | MLX90395_AXIS_X | MLX90395_AXIS_T)

typedef enum {
    START_BURST_MODE            = 0x01 << 4,
    START_WOC_MODE              = 0x02 << 4,
    START_SINGLE_MEASURE_MODE   = 0x03 << 4,
    READ_MEASURMENTS            = 0x04 << 4,
    SPI_READ_REGISTER           = 0x05 << 4,
    SPI_WRITE_REGISTER          = 0x06 << 4,
    EXIT_MODE                   = 0x08 << 4,
    READ_VOLTAGE                = 0x0C << 4,
    MEMORY_RECAL                = 0x0D << 4,
    MEMORY_STORE                = 0x0E << 4,
    RESET                       = 0x0F << 4,
} MLX90395_COMMANDS_t;

typedef enum {
    MLX90395_RANGE_50mT  = MLX90395_DEFAULT_ADDRESS + 0,
    MLX90395_RANGE_120mT = MLX90395_DEFAULT_ADDRESS + 1,
} MLX90395_range_t;

typedef struct {
    int32_t x;
    int32_t y;
    int32_t z;
} MLX90395_axis_t;

typedef struct{
    uint8_t status;
    uint8_t crc;
    MLX90395_axis_t magnetic;
    uint16_t temperature;
    uint16_t voltage;
} MLX90395_reads_t;


uint64_t MLX90395_getID(uint channel, MLX90395_range_t range);
error_t MLX90395_setHardwareOffset(uint channel, MLX90395_range_t range, MLX90395_axis_t offset);
error_t MLX90395_enableTcmpAndOffset(uint channel, MLX90395_range_t range, bool enable);

error_t MLX90395_readReg(uint channel, MLX90395_range_t range, uint8_t address, uint16_t *data);
error_t MLX90395_writeReg(uint channel, MLX90395_range_t range, uint8_t address, uint16_t data);

error_t MLX90395_setMode(uint channel, MLX90395_range_t range, MLX90395_COMMANDS_t mode, uint axis);
MLX90395_reads_t MLX90395_readMeasurements(uint channel, MLX90395_range_t range);
MLX90395_reads_t MLX90395_singleMeasure(uint channel, MLX90395_range_t range, uint8_t measureAxis);


static inline void MLX90395_printMagnetics(MLX90395_axis_t magnetic){
    printf("Magnetic field: %iuT, %iuT, %iuT\n", magnetic.x, magnetic.y, magnetic.x);
}

static inline void MLX90395_printMeasurements(MLX90395_reads_t reads){
    printf("Status: %i, CRC: %i\n", reads.status, reads.crc);
    MLX90395_printMagnetics(reads.magnetic);
    printf("Temperature: %iC\n", reads.temperature);
    printf("Voltage: %iV\n", reads.voltage);
}

static inline MLX90395_axis_t MLX90395_addAxis(MLX90395_axis_t a, MLX90395_axis_t b){
    return (MLX90395_axis_t){
        .x = a.x + b.x,
        .y = a.y + b.y,
        .z = a.z + b.z,
    };
}

static inline MLX90395_axis_t MLX90395_divideAxis(MLX90395_axis_t axis, int devider){
    return (MLX90395_axis_t){
        .x = axis.x / devider,
        .y = axis.y / devider,
        .z = axis.z / devider,
    };
}

#endif
