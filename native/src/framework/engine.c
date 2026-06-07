#include "ascent/framework/engine.h"

#include <string.h>

void engine_init(AscentEngine *engine) {
    memset(engine, 0, sizeof(*engine));
    play_init(&engine->play);
    engine->hash_mb = 64;
    engine->max_multipv = ASCENT_MAX_MULTIPV;
}

void engine_set_fen(AscentEngine *engine, const char *fen) {
    play_set_fen(&engine->play, fen);
}

void engine_new_game(AscentEngine *engine) {
    play_init(&engine->play);
    engine->limits.stopped = false;
}

void engine_stop(AscentEngine *engine) {
    engine->limits.stopped = true;
    search_stop();
}

SearchResult engine_analyze(
    AscentEngine *engine,
    SearchLimits limits,
    SearchInfoCallback on_info,
    void *userdata
) {
    return search_analyze(
        &engine->play,
        limits,
        engine->max_multipv,
        on_info,
        userdata
    );
}
