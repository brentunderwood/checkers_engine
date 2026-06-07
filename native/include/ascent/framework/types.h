#ifndef ASCENT_FRAMEWORK_TYPES_H
#define ASCENT_FRAMEWORK_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define ASCENT_MAX_FEN_LEN 256
#define ASCENT_MAX_MOVE_LEN 64
#define ASCENT_MAX_MOVES 256
#define ASCENT_MAX_PV_LEN 1024
#define ASCENT_MAX_MULTIPV 256

typedef int32_t Score;

#define ASCENT_SCORE_MATE 1000000
#define ASCENT_SCORE_NONE (-ASCENT_SCORE_MATE * 2)

typedef struct SearchLimits {
    int depth;
    int movetime_ms;
    bool infinite;
    volatile bool stopped;
} SearchLimits;

typedef struct SearchLine {
    int multipv;
    int depth;
    Score score_cp;
    int mate;
    bool score_is_mate;
    uint64_t nodes;
    int time_ms;
    char root_move[ASCENT_MAX_MOVE_LEN];
    char pv[ASCENT_MAX_PV_LEN];
} SearchLine;

typedef struct SearchResult {
    char best_move[ASCENT_MAX_MOVE_LEN];
    bool has_best_move;
    int line_count;
    SearchLine lines[ASCENT_MAX_MULTIPV];
} SearchResult;

#endif
