#ifndef BPROBE_H
#define BPROBE_H

#include "mlx90395.h"

typedef struct {
    MLX90395_axis_t range_50mT;
    MLX90395_axis_t range_120mT;
} BProbe_reads_t;


BProbe_reads_t BProbe_read(uint channel);
void BProbe_multipleReadAverage(uint channelMask, BProbe_reads_t results[12], uint sampleNum);

static inline void BProbe_print(BProbe_reads_t reads){
    printf(" %i, %i, %i, %i, %i, %i,",
        reads.range_50mT.x,
        reads.range_50mT.y,
        reads.range_50mT.z,
        reads.range_120mT.x,
        reads.range_120mT.y,
        reads.range_120mT.z
    );
}

static inline int BProbe_FStream(BProbe_reads_t reads, char *buffer){
    return sprintf(buffer, " %i, %i, %i, %i, %i, %i,",
        reads.range_50mT.x,
        reads.range_50mT.y,
        reads.range_50mT.z,
        reads.range_120mT.x,
        reads.range_120mT.y,
        reads.range_120mT.z
    );
}

static inline void BProbe_multiplePrint(uint channelMask, BProbe_reads_t reads[12]){
    for (uint i = 0; i < 12; i++){
        if (channelMask & 1){
            BProbe_print(reads[i]);
        } else {
            printf(" , , , , , ,");
        }
        channelMask = channelMask >> 1;
    }
    printf("\n");
}

static inline int BProbe_multipleFStream(uint channelMask, BProbe_reads_t reads[12], char *buffer){
    int offset = 0;

    for (uint i = 0; i < 12; i++) {
        if (channelMask & 1) {
            offset += BProbe_FStream(reads[i], buffer + offset);
        } else {
            offset += sprintf(buffer + offset, " , , , , , ,");
        }
        channelMask >>= 1;
    }

    offset += sprintf(buffer + offset, "\n\r");
    return offset;
}


static inline BProbe_reads_t BProbe_addReads(BProbe_reads_t a, BProbe_reads_t b){
    return (BProbe_reads_t){
        .range_50mT = MLX90395_addAxis(a.range_50mT, b.range_50mT),
        .range_120mT= MLX90395_addAxis(a.range_120mT, b.range_120mT)
    };
}

static inline BProbe_reads_t BProbe_divideReads(BProbe_reads_t reads, int divider){
    return (BProbe_reads_t){
        .range_50mT = MLX90395_divideAxis(reads.range_50mT, divider),
        .range_120mT= MLX90395_divideAxis(reads.range_120mT, divider),
    };
}

static inline BProbe_reads_t BProbe_readAverage(uint channel, uint sampleNum){
    BProbe_reads_t avg = {{0, 0, 0}, {0, 0, 0}};
    for (uint i = 0 ; i < sampleNum; i++){
        BProbe_reads_t sample = BProbe_read(channel);
        avg = BProbe_addReads(avg, sample);
    }
    return BProbe_divideReads(avg, sampleNum);
}

static inline void BProbe_multipleRead(uint channelMask, BProbe_reads_t results[12]){
    for (uint i = 0; i < 12; i++){
        if (channelMask & 1){
            results[i] = BProbe_read(i);
        }
        channelMask = channelMask >> 1;
    }
}


#endif
