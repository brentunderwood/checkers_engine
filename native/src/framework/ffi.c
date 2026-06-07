#include "ascent/framework/ffi.h"
#include "ascent/framework/uci.h"
#include "ascent/play/play.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#else
#include <unistd.h>
#endif

#define NUM_PIPES 2
#define PARENT_WRITE_PIPE 0
#define PARENT_READ_PIPE 1
#define READ_FD 0
#define WRITE_FD 1

static const char QUITOK[] = "quitok\n";

typedef struct EngineContext {
    int pipes[NUM_PIPES][2];
    char buffer[256];
    int disposed;
} EngineContext;

static int64_t g_next_handle = 1;
static EngineContext *g_contexts[64];

static EngineContext *get_context(int64_t handle) {
    if (handle <= 0 || handle >= 64) {
        return NULL;
    }
    return g_contexts[handle];
}

static int stdin_read_line(char *buf, int max_len, void *userdata) {
    EngineContext *ctx = (EngineContext *)userdata;
    if (!ctx || max_len <= 0) {
        return -1;
    }

    int out = 0;
    while (out + 1 < max_len) {
        char ch = 0;
#ifdef _WIN32
        const int read_count = _read(ctx->pipes[PARENT_WRITE_PIPE][READ_FD], &ch, 1);
#else
        const ssize_t read_count = read(ctx->pipes[PARENT_WRITE_PIPE][READ_FD], &ch, 1);
#endif
        if (read_count <= 0) {
            break;
        }
        buf[out++] = ch;
        if (ch == '\n') {
            break;
        }
    }

    if (out == 0) {
        return -1;
    }
    buf[out] = '\0';
    return out;
}

static void stdout_write_line(const char *line, void *userdata) {
    EngineContext *ctx = (EngineContext *)userdata;
    if (!ctx || !line) {
        return;
    }

    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "%s\n", line);

#ifdef _WIN32
    _write(ctx->pipes[PARENT_READ_PIPE][WRITE_FD], buffer, (unsigned int)strlen(buffer));
#else
    write(ctx->pipes[PARENT_READ_PIPE][WRITE_FD], buffer, strlen(buffer));
#endif
}

int64_t checkers_engine_create(void) {
    const int64_t handle = g_next_handle++;
    if (handle >= 64) {
        return 0;
    }

    EngineContext *ctx = calloc(1, sizeof(EngineContext));
    if (!ctx) {
        return 0;
    }

#ifdef _WIN32
    if (_pipe(ctx->pipes[PARENT_READ_PIPE], 256, _O_BINARY) != 0 ||
        _pipe(ctx->pipes[PARENT_WRITE_PIPE], 256, _O_BINARY) != 0) {
        free(ctx);
        return 0;
    }
#else
    if (pipe(ctx->pipes[PARENT_READ_PIPE]) != 0 || pipe(ctx->pipes[PARENT_WRITE_PIPE]) != 0) {
        free(ctx);
        return 0;
    }
#endif

    g_contexts[handle] = ctx;
    return handle;
}

int checkers_engine_main(int64_t handle) {
    EngineContext *ctx = get_context(handle);
    if (!ctx || ctx->disposed) {
        return 1;
    }

    const int rc = checkers_engine_embedded_main(stdin_read_line, stdout_write_line, ctx);

#ifdef _WIN32
    _write(ctx->pipes[PARENT_READ_PIPE][WRITE_FD], QUITOK, (unsigned int)strlen(QUITOK));
#else
    write(ctx->pipes[PARENT_READ_PIPE][WRITE_FD], QUITOK, strlen(QUITOK));
#endif

    return rc;
}

ascent_ssize_t checkers_engine_stdin_write(int64_t handle, char *data) {
    EngineContext *ctx = get_context(handle);
    if (!ctx || ctx->disposed || !data) {
        return -1;
    }

#ifdef _WIN32
    return _write(ctx->pipes[PARENT_WRITE_PIPE][WRITE_FD], data, (unsigned int)strlen(data));
#else
    return write(ctx->pipes[PARENT_WRITE_PIPE][WRITE_FD], data, strlen(data));
#endif
}

char *checkers_engine_stdout_read(int64_t handle) {
    EngineContext *ctx = get_context(handle);
    if (!ctx || ctx->disposed) {
        return NULL;
    }

#ifdef _WIN32
    const int count = _read(ctx->pipes[PARENT_READ_PIPE][READ_FD], ctx->buffer, (unsigned int)sizeof(ctx->buffer) - 1);
#else
    const ssize_t count = read(ctx->pipes[PARENT_READ_PIPE][READ_FD], ctx->buffer, sizeof(ctx->buffer) - 1);
#endif
    if (count < 0) {
        return NULL;
    }

    ctx->buffer[count] = '\0';
    if (strcmp(ctx->buffer, QUITOK) == 0) {
        return NULL;
    }
    return ctx->buffer;
}

int checkers_engine_dispose(int64_t handle) {
    EngineContext *ctx = get_context(handle);
    if (!ctx) {
        return 1;
    }

    ctx->disposed = 1;

#ifdef _WIN32
    _close(ctx->pipes[PARENT_READ_PIPE][READ_FD]);
    _close(ctx->pipes[PARENT_READ_PIPE][WRITE_FD]);
    _close(ctx->pipes[PARENT_WRITE_PIPE][READ_FD]);
    _close(ctx->pipes[PARENT_WRITE_PIPE][WRITE_FD]);
#else
    close(ctx->pipes[PARENT_READ_PIPE][READ_FD]);
    close(ctx->pipes[PARENT_READ_PIPE][WRITE_FD]);
    close(ctx->pipes[PARENT_WRITE_PIPE][READ_FD]);
    close(ctx->pipes[PARENT_WRITE_PIPE][WRITE_FD]);
#endif

    free(ctx);
    g_contexts[handle] = NULL;
    return 0;
}

int checkers_play_generate_moves(
    const char *fen,
    char *moves_flat,
    int max_moves,
    int move_len
) {
    if (!fen || !moves_flat || max_moves <= 0 || move_len <= 0) {
        return 0;
    }

    char moves[ASCENT_MAX_MOVES][ASCENT_MAX_MOVE_LEN];
    const int count = play_generate_moves_from_fen(fen, moves, max_moves);
    for (int i = 0; i < count; ++i) {
        strncpy(moves_flat + (i * move_len), moves[i], (size_t)move_len - 1);
        moves_flat[i * move_len + move_len - 1] = '\0';
    }
    return count;
}

int checkers_play_make_move(
    const char *fen,
    const char *move,
    char *out_fen,
    int out_fen_len
) {
    if (!fen || !move || !out_fen || out_fen_len <= 0) {
        return 0;
    }
    return play_make_move_from_fen(fen, move, out_fen, (size_t)out_fen_len) ? 1 : 0;
}

void checkers_play_print_fen(const char *fen) {
    play_print_fen(fen);
}

int checkers_play_format_board(const char *fen, char *out_board, int out_board_len) {
    if (!fen || !out_board || out_board_len <= 0) {
        return 0;
    }
    play_format_board_from_fen(fen, out_board, (size_t)out_board_len);
    return 1;
}
