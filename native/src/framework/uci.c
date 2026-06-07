#include "ascent/framework/uci.h"

#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <inttypes.h>

typedef struct InfoBridge {
    UciContext *ctx;
    uint64_t nodes;
} InfoBridge;

static void write_out(UciContext *ctx, const char *fmt, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    if (ctx->write_line) {
        ctx->write_line(buffer, ctx->write_userdata);
    }
}

static Score line_score_first_player(const UciContext *ctx, const SearchLine *line) {
    const int side = play_side_to_move(&ctx->engine.play);
    if (line->score_is_mate) {
        return line->mate;
    }
    return side == 0 ? line->score_cp : (Score)(-line->score_cp);
}

static void emit_search_line(UciContext *ctx, InfoBridge *bridge, const SearchLine *line) {
    const Score score = line_score_first_player(ctx, line);

    if (line->score_is_mate) {
        write_out(
            ctx,
            "info depth %d multipv %d score mate %d nodes %" PRIu64 " time %d pv %s",
            line->depth,
            line->multipv,
            (int)score,
            bridge->nodes,
            line->time_ms,
            line->pv
        );
    } else {
        write_out(
            ctx,
            "info depth %d multipv %d score cp %d nodes %" PRIu64 " time %d pv %s",
            line->depth,
            line->multipv,
            (int)score,
            bridge->nodes,
            line->time_ms,
            line->pv
        );
    }
}

static void on_search_info(const SearchLine *line, void *userdata) {
    InfoBridge *bridge = (InfoBridge *)userdata;
    bridge->nodes = line->nodes;
    emit_search_line(bridge->ctx, bridge, line);
}

static void send_id(UciContext *ctx) {
    write_out(ctx, "id name Ascent Checkers Engine");
    write_out(ctx, "id author ascent_games");
    write_out(ctx, "option name Hash type spin default 64 min 1 max 1024");
    write_out(ctx, "option name Threads type spin default 1 min 1 max 1");
    write_out(
        ctx,
        "option name MultiPV type spin default %d min 1 max %d",
        ASCENT_MAX_MULTIPV,
        ASCENT_MAX_MULTIPV
    );
}

static void handle_position(UciContext *ctx, const char *args) {
    char buffer[512];
    strncpy(buffer, args, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    ascent_trim(buffer);

    if (ascent_starts_with(buffer, "startpos")) {
        play_init(&ctx->engine.play);
        return;
    }

    if (ascent_starts_with(buffer, "fen")) {
        const char *fen = buffer + 3;
        while (*fen == ' ' || *fen == '\t') {
            fen++;
        }
        play_set_fen(&ctx->engine.play, fen);
    }
}

static void handle_go(UciContext *ctx, const char *args) {
    char buffer[256];
    strncpy(buffer, args ? args : "", sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    ascent_trim(buffer);

    SearchLimits limits = {0};
    limits.depth = 0;
    limits.movetime_ms = 0;
    limits.infinite = false;
    limits.stopped = false;

    char *saveptr = NULL;
    for (char *token = ascent_strtok(buffer, " ", &saveptr);
         token != NULL;
         token = ascent_strtok(NULL, " ", &saveptr)) {
        if (strcmp(token, "depth") == 0) {
            token = ascent_strtok(NULL, " ", &saveptr);
            limits.depth = token ? atoi(token) : 0;
        } else if (strcmp(token, "movetime") == 0) {
            token = ascent_strtok(NULL, " ", &saveptr);
            limits.movetime_ms = token ? atoi(token) : 0;
        } else if (strcmp(token, "infinite") == 0) {
            limits.infinite = true;
        }
    }

    if (limits.infinite) {
        limits.depth = 64;
    } else if (limits.depth == 0 && limits.movetime_ms == 0) {
        limits.depth = 8;
    }

    ctx->engine.limits = limits;
    search_init();

    InfoBridge bridge = { .ctx = ctx, .nodes = 0 };
    const SearchResult result = engine_analyze(&ctx->engine, limits, on_search_info, &bridge);

    if (result.has_best_move) {
        write_out(ctx, "bestmove %s", result.best_move);
    } else {
        write_out(ctx, "bestmove (none)");
    }
}

static void handle_setoption(UciContext *ctx, const char *args) {
    char buffer[256];
    strncpy(buffer, args ? args : "", sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    ascent_trim(buffer);

    if (strstr(buffer, "name Hash") != NULL) {
        char *value = strstr(buffer, "value ");
        if (value) {
            ctx->engine.hash_mb = atoi(value + 6);
        }
        return;
    }

    if (strstr(buffer, "name MultiPV") != NULL) {
        char *value = strstr(buffer, "value ");
        if (value) {
            int multipv = atoi(value + 6);
            if (multipv < 1) {
                multipv = 1;
            }
            if (multipv > ASCENT_MAX_MULTIPV) {
                multipv = ASCENT_MAX_MULTIPV;
            }
            ctx->engine.max_multipv = multipv;
        }
    }
}

static void handle_command(UciContext *ctx, char *line) {
    ascent_trim(line);
    if (line[0] == '\0') {
        return;
    }

    if (strcmp(line, "uci") == 0) {
        send_id(ctx);
        write_out(ctx, "uciok");
        return;
    }

    if (strcmp(line, "isready") == 0) {
        write_out(ctx, "readyok");
        return;
    }

    if (strcmp(line, "ucinewgame") == 0) {
        engine_new_game(&ctx->engine);
        return;
    }

    if (strcmp(line, "stop") == 0) {
        engine_stop(&ctx->engine);
        return;
    }

    if (strcmp(line, "quit") == 0) {
        return;
    }

    if (ascent_starts_with(line, "position")) {
        handle_position(ctx, line + strlen("position"));
        return;
    }

    if (ascent_starts_with(line, "go")) {
        const char *args = line + 2;
        while (*args == ' ' || *args == '\t') {
            args++;
        }
        handle_go(ctx, args);
        return;
    }

    if (ascent_starts_with(line, "setoption")) {
        handle_setoption(ctx, line + strlen("setoption"));
    }
}

void uci_init(UciContext *ctx) {
    memset(ctx, 0, sizeof(*ctx));
    engine_init(&ctx->engine);
}

void uci_loop(UciContext *ctx, int (*read_line)(char *buf, int max_len, void *userdata), void *read_userdata) {
    char line[512];
    for (;;) {
        const int n = read_line(line, (int)sizeof(line), read_userdata);
        if (n <= 0) {
            break;
        }
        if (strcmp(line, "quit") == 0) {
            break;
        }
        handle_command(ctx, line);
    }
}

int checkers_engine_embedded_main(
    int (*read_line)(char *buf, int max_len, void *userdata),
    void (*write_line)(const char *line, void *userdata),
    void *userdata
) {
    UciContext ctx;
    uci_init(&ctx);
    ctx.write_line = write_line;
    ctx.write_userdata = userdata;
    uci_loop(&ctx, read_line, userdata);
    return 0;
}
