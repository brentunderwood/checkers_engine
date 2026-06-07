#ifndef ASCENT_FRAMEWORK_ENGINE_H
#define ASCENT_FRAMEWORK_ENGINE_H

#include "types.h"
#include "../play/play.h"
#include "../search/search.h"

typedef struct AscentEngine {
    PlayState play;
    SearchLimits limits;
    int hash_mb;
    int max_multipv;
} AscentEngine;

void engine_init(AscentEngine *engine);
void engine_set_fen(AscentEngine *engine, const char *fen);
void engine_new_game(AscentEngine *engine);
void engine_stop(AscentEngine *engine);
SearchResult engine_analyze(AscentEngine *engine, SearchLimits limits, SearchInfoCallback on_info, void *userdata);

#endif
