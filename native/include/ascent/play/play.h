#ifndef ASCENT_PLAY_H
#define ASCENT_PLAY_H

#include "../framework/types.h"

#define ASCENT_STARTING_FEN "1-12/21-32/-/- b - 0 1"
#define PLAY_BOARD_SQUARES 32

typedef struct PlayState {
    char fen[ASCENT_MAX_FEN_LEN];
    int ply;
    char last_move[ASCENT_MAX_MOVE_LEN];
} PlayState;

typedef struct PlayParsedFen {
    char board[PLAY_BOARD_SQUARES + 1];
    bool side_b;
    int jumper;
    int halfmove;
} PlayParsedFen;

void play_init(PlayState *state);
bool play_set_fen(PlayState *state, const char *fen);
const char *play_get_fen(const PlayState *state);

bool play_parse_fen(const char *fen, PlayParsedFen *out);

/* Material eval in centipawns from first player's perspective (S/K positive). */
Score play_evaluate_from_fen(const char *fen);
Score evaluate_position(const PlayState *state);

/* Returns number of legal moves written to [moves]. Each move is UCI text (e.g. 11-15). */
int play_generate_moves_from_fen(
    const char *fen,
    char moves[][ASCENT_MAX_MOVE_LEN],
    int max_moves
);

bool play_make_move_from_fen(const char *fen, const char *move, char *out_fen, size_t out_fen_len);

void play_print_fen(const char *fen);

void play_format_board_from_fen(const char *fen, char *out, size_t out_len);
void play_print_board_from_fen(const char *fen);

int play_generate_moves(const PlayState *state, char moves[][ASCENT_MAX_MOVE_LEN], int max_moves);

bool play_make_move(const PlayState *state, const char *move, PlayState *out);
void play_copy_state(const PlayState *src, PlayState *dst);

/* 0 = first player (FEN `b`), 1 = second player (FEN `w`). */
int play_side_to_move(const PlayState *state);

#endif
