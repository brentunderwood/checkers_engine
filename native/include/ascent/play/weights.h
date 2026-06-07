#ifndef ASCENT_PLAY_WEIGHTS_H
#define ASCENT_PLAY_WEIGHTS_H

#include "../framework/types.h"

#define PLAY_WEIGHT_S_LOWER (-100)
#define PLAY_WEIGHT_S_UPPER 100
#define PLAY_WEIGHT_K_LOWER (-300)
#define PLAY_WEIGHT_K_UPPER 300

static inline Score play_piece_weight(char piece) {
    switch (piece) {
        case 's':
            return PLAY_WEIGHT_S_LOWER;
        case 'S':
            return PLAY_WEIGHT_S_UPPER;
        case 'k':
            return PLAY_WEIGHT_K_LOWER;
        case 'K':
            return PLAY_WEIGHT_K_UPPER;
        default:
            return 0;
    }
}

#endif
