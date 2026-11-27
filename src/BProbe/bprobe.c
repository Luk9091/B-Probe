#include "bprobe.h"

#include <memory.h>

#include "i2c.h"


BProbe_reads_t BProbe_read(uint channel){
    I2C_initChannel(channel);
    MLX90395_setMode(channel, MLX90395_RANGE_50mT, START_SINGLE_MEASURE_MODE, MLX90395_AXIS_ALL);
    MLX90395_setMode(channel, MLX90395_RANGE_120mT, START_SINGLE_MEASURE_MODE, MLX90395_AXIS_ALL);

    MLX90395_reads_t reads_50mT = MLX90395_readMeasurements(channel, MLX90395_RANGE_50mT);
    MLX90395_reads_t reads_120mT = MLX90395_readMeasurements(channel, MLX90395_RANGE_120mT);

    I2C_deinitChannel(channel);
    return (BProbe_reads_t){
        .range_50mT = reads_50mT.magnetic,
        .range_120mT= reads_120mT.magnetic
    };
}

void BProbe_multipleReadAverage(uint channelMask, BProbe_reads_t results[12], uint sampleNum){
    BProbe_reads_t avg[12] = {0};
    for (uint i = 0; i < sampleNum; i++){
        BProbe_reads_t samples[12] = {0};
        BProbe_multipleRead(channelMask, samples);

        for (uint j = 0; j < 12; j++){
            avg[j] = BProbe_addReads(avg[j], samples[j]);
        }
    }

    for (uint j = 0; j < 12; j++){
        avg[j] = BProbe_divideReads(avg[j], sampleNum);
    }
    memcpy(results, avg, 12*sizeof(BProbe_reads_t));
}
