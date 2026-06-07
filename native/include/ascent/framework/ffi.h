#ifndef ASCENT_FRAMEWORK_FFI_H
#define ASCENT_FRAMEWORK_FFI_H

#include <stdint.h>

#ifdef _WIN32
#include <BaseTsd.h>
typedef SSIZE_T ascent_ssize_t;
#else
#include <sys/types.h>
typedef ssize_t ascent_ssize_t;
#endif

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int64_t checkers_engine_create(void);
int checkers_engine_main(int64_t handle);
ascent_ssize_t checkers_engine_stdin_write(int64_t handle, char *data);
char *checkers_engine_stdout_read(int64_t handle);
int checkers_engine_dispose(int64_t handle);

int checkers_play_generate_moves(const char *fen, char *moves_flat, int max_moves, int move_len);
int checkers_play_make_move(const char *fen, const char *move, char *out_fen, int out_fen_len);
void checkers_play_print_fen(const char *fen);
int checkers_play_format_board(const char *fen, char *out_board, int out_board_len);

#ifdef __cplusplus
}
#endif

#endif
