#include "ascent/play/play.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#include "ascent/play/weights.h"

#define PLAY_NUM_SQUARES PLAY_BOARD_SQUARES
#define PLAY_EMPTY '-'

typedef struct {
    int land;
    int cap;
} JumpPair;

static const int k_adjacent[PLAY_NUM_SQUARES + 1][4] = {
    {0},
    {5, 6, 0, 0},
    {6, 7, 0, 0},
    {7, 8, 0, 0},
    {8, 0, 0, 0},
    {1, 9, 0, 0},
    {1, 2, 9, 10},
    {2, 3, 10, 11},
    {3, 4, 11, 12},
    {5, 6, 13, 14},
    {6, 7, 14, 15},
    {7, 8, 15, 16},
    {8, 16, 0, 0},
    {9, 17, 0, 0},
    {9, 10, 17, 18},
    {10, 11, 18, 19},
    {11, 12, 19, 20},
    {13, 14, 21, 22},
    {14, 15, 22, 23},
    {15, 16, 23, 24},
    {16, 24, 0, 0},
    {17, 25, 0, 0},
    {17, 18, 25, 26},
    {18, 19, 26, 27},
    {19, 20, 27, 28},
    {21, 22, 29, 30},
    {22, 23, 30, 31},
    {23, 24, 31, 32},
    {24, 32, 0, 0},
    {25, 0, 0, 0},
    {25, 26, 0, 0},
    {26, 27, 0, 0},
    {27, 28, 0, 0},
};

static const JumpPair k_jumps[PLAY_NUM_SQUARES + 1][4] = {
    {},
    {{10, 6}, {0, 0}, {0, 0}, {0, 0}},
    {{9, 6}, {11, 7}, {0, 0}, {0, 0}},
    {{10, 7}, {12, 8}, {0, 0}, {0, 0}},
    {{11, 8}, {0, 0}, {0, 0}, {0, 0}},
    {{14, 9}, {0, 0}, {0, 0}, {0, 0}},
    {{13, 9}, {15, 10}, {0, 0}, {0, 0}},
    {{14, 10}, {16, 11}, {0, 0}, {0, 0}},
    {{15, 11}, {0, 0}, {0, 0}, {0, 0}},
    {{2, 6}, {18, 14}, {0, 0}, {0, 0}},
    {{1, 6}, {3, 7}, {17, 14}, {19, 15}},
    {{2, 7}, {4, 8}, {18, 15}, {20, 16}},
    {{3, 8}, {19, 16}, {0, 0}, {0, 0}},
    {{6, 9}, {22, 17}, {0, 0}, {0, 0}},
    {{5, 9}, {7, 10}, {21, 17}, {23, 18}},
    {{6, 10}, {8, 11}, {22, 18}, {24, 19}},
    {{7, 11}, {23, 19}, {0, 0}, {0, 0}},
    {{10, 14}, {26, 22}, {0, 0}, {0, 0}},
    {{9, 14}, {11, 15}, {25, 22}, {27, 23}},
    {{10, 15}, {12, 16}, {26, 23}, {28, 24}},
    {{11, 16}, {27, 24}, {0, 0}, {0, 0}},
    {{14, 17}, {30, 25}, {0, 0}, {0, 0}},
    {{13, 17}, {15, 18}, {29, 25}, {31, 26}},
    {{14, 18}, {16, 19}, {30, 26}, {32, 27}},
    {{15, 19}, {31, 27}, {0, 0}, {0, 0}},
    {{18, 22}, {0, 0}, {0, 0}, {0, 0}},
    {{17, 22}, {19, 23}, {0, 0}, {0, 0}},
    {{18, 23}, {20, 24}, {0, 0}, {0, 0}},
    {{19, 24}, {0, 0}, {0, 0}, {0, 0}},
    {{22, 25}, {0, 0}, {0, 0}, {0, 0}},
    {{21, 25}, {23, 26}, {0, 0}, {0, 0}},
    {{22, 26}, {24, 27}, {0, 0}, {0, 0}},
    {{23, 27}, {0, 0}, {0, 0}, {0, 0}},
};

static const char k_section_pieces[] = {'S', 's', 'k', 'K'};

static int square_row(int sq) {
    return (sq - 1) / 4;
}

static int square_col(int sq) {
    const int row = square_row(sq);
    return ((sq * 2) % 8 - row % 2 - 1) % 8;
}

static bool square_valid(int sq) {
    return sq >= 1 && sq <= PLAY_NUM_SQUARES;
}

static bool is_lower_piece(char piece) {
    return piece == 's' || piece == 'k';
}

static bool is_upper_piece(char piece) {
    return piece == 'S' || piece == 'K';
}

static bool pieces_opposite(char a, char b) {
    if (a == PLAY_EMPTY || b == PLAY_EMPTY) {
        return false;
    }
    return (is_lower_piece(a) && is_upper_piece(b)) || (is_upper_piece(a) && is_lower_piece(b));
}

static bool piece_matches_side(char piece, bool side_b) {
    if (piece == PLAY_EMPTY) {
        return false;
    }
    return side_b ? is_upper_piece(piece) : is_lower_piece(piece);
}

static void fill_squares_from_token(char piece, const char *token, char board[PLAY_NUM_SQUARES + 1]) {
    if (!token || token[0] == '-' || token[0] == '\0') {
        return;
    }

    const char *cursor = token;
    while (*cursor != '\0') {
        while (*cursor == ',') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        const char *part_start = cursor;
        while (*cursor != '\0' && *cursor != ',') {
            cursor++;
        }

        const char *dash = part_start;
        while (dash < cursor && *dash != '-') {
            dash++;
        }

        if (dash < cursor) {
            const int start = atoi(part_start);
            const int end = atoi(dash + 1);
            for (int sq = start; sq <= end; ++sq) {
                if (square_valid(sq)) {
                    board[sq] = piece;
                }
            }
        } else {
            char single[16];
            const size_t len = (size_t)(cursor - part_start);
            if (len >= sizeof(single)) {
                continue;
            }
            memcpy(single, part_start, len);
            single[len] = '\0';
            const int sq = atoi(single);
            if (square_valid(sq)) {
                board[sq] = piece;
            }
        }
    }
}

static void parse_position_section(const char *position, char board[PLAY_NUM_SQUARES + 1]) {
    for (int sq = 1; sq <= PLAY_NUM_SQUARES; ++sq) {
        board[sq] = PLAY_EMPTY;
    }

    char copy[256];
    strncpy(copy, position, sizeof(copy) - 1);
    copy[sizeof(copy) - 1] = '\0';

    const char *cursor = copy;
    for (int i = 0; i < 4; ++i) {
        if (*cursor == '\0') {
            break;
        }

        const char *segment_start = cursor;
        while (*cursor != '\0' && *cursor != '/') {
            cursor++;
        }

        char segment[64];
        const size_t len = (size_t)(cursor - segment_start);
        if (len >= sizeof(segment)) {
            return;
        }
        memcpy(segment, segment_start, len);
        segment[len] = '\0';

        fill_squares_from_token(k_section_pieces[i], segment, board);

        if (*cursor == '/') {
            cursor++;
        }
    }
}

static void append_run(char *out, size_t out_len, int start, int end, bool first_in_section) {
    char token[32];
    const char *prefix = first_in_section ? "" : ",";
    if (start == end) {
        snprintf(token, sizeof(token), "%s%d", prefix, start);
    } else {
        snprintf(token, sizeof(token), "%s%d-%d", prefix, start, end);
    }
    strncat(out, token, out_len - strlen(out) - 1);
}

static void craft_position_section(const char board[PLAY_NUM_SQUARES + 1], char *out, size_t out_len) {
    out[0] = '\0';

    for (int p = 0; p < 4; ++p) {
        if (p > 0) {
            strncat(out, "/", out_len - strlen(out) - 1);
        }

        const char piece = k_section_pieces[p];
        int run_start = 0;
        int run_len = 0;
        bool wrote = false;
        bool first_in_section = true;

        for (int sq = 1; sq <= PLAY_NUM_SQUARES; ++sq) {
            if (board[sq] == piece) {
                if (run_len == 0) {
                    run_start = sq;
                }
                run_len++;
            } else if (run_len > 0) {
                append_run(out, out_len, run_start, run_start + run_len - 1, first_in_section);
                first_in_section = false;
                wrote = true;
                run_len = 0;
            }
        }

        if (run_len > 0) {
            append_run(out, out_len, run_start, run_start + run_len - 1, first_in_section);
            wrote = true;
        }

        if (!wrote) {
            strncat(out, "-", out_len - strlen(out) - 1);
        }
    }
}

typedef PlayParsedFen FenState;

bool play_parse_fen(const char *fen, PlayParsedFen *state) {
    if (!fen || !state) {
        return false;
    }

    char copy[ASCENT_MAX_FEN_LEN];
    strncpy(copy, fen, sizeof(copy) - 1);
    copy[sizeof(copy) - 1] = '\0';

    char *parts[8] = {0};
    int count = 0;
    char *cursor = copy;
    while (count < 8) {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }
        parts[count++] = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\r' && *cursor != '\n') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }
        *cursor = '\0';
        cursor++;
    }
    if (count < 2) {
        return false;
    }

    parse_position_section(parts[0], state->board);
    state->side_b = (parts[1][0] == 'b');
    state->jumper = -1;
    if (count >= 3 && parts[2][0] != '-' && parts[2][0] != '\0') {
        state->jumper = atoi(parts[2]);
    }
    state->halfmove = (count >= 4) ? atoi(parts[3]) : 0;
    return true;
}

static void write_fen(const FenState *state, char *out, size_t out_len) {
    char position[128];
    craft_position_section(state->board, position, sizeof(position));

    const char *jumper = "-";
    char jumper_buf[8];
    if (state->jumper >= 1 && state->jumper <= PLAY_NUM_SQUARES) {
        snprintf(jumper_buf, sizeof(jumper_buf), "%d", state->jumper);
        jumper = jumper_buf;
    }

    snprintf(
        out,
        out_len,
        "%s %c %s %d 1",
        position,
        state->side_b ? 'b' : 'w',
        jumper,
        state->halfmove
    );
}

static bool coordinate_to_square(int row, int col, int *sq) {
    const int start_col = (row % 2 == 0) ? 1 : 0;
    if (col < 0 || col > 7 || (col - start_col) % 2 != 0) {
        return false;
    }

    const int index_in_row = (col - start_col) / 2;
    const int square = row * 4 + index_in_row + 1;
    if (!square_valid(square)) {
        return false;
    }

    if (sq) {
        *sq = square;
    }
    return true;
}

void play_format_board_from_fen(const char *fen, char *out, size_t out_len) {
    if (!out || out_len == 0) {
        return;
    }
    out[0] = '\0';

    FenState state;
    if (!play_parse_fen(fen, &state)) {
        snprintf(out, out_len, "(invalid fen)");
        return;
    }

    size_t used = 0;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            int sq = 0;
            const char cell = coordinate_to_square(row, col, &sq) ? state.board[sq] : ' ';
            const int written = snprintf(out + used, out_len - used, "%c", cell);
            if (written < 0 || (size_t)written >= out_len - used) {
                return;
            }
            used += (size_t)written;
        }

        if (row < 7) {
            const int nl = snprintf(out + used, out_len - used, "\n");
            if (nl < 0 || (size_t)nl >= out_len - used) {
                return;
            }
            used += (size_t)nl;
        }
    }
}

void play_print_board_from_fen(const char *fen) {
    char board[512];
    play_format_board_from_fen(fen, board, sizeof(board));
    printf("Board:\n%s\n", board);
}

void play_print_fen(const char *fen) {
    printf("FEN: %s\n", fen ? fen : "(null)");
    play_print_board_from_fen(fen);
}

static bool direction_ok(char piece, int from_sq, int to_sq) {
    if (piece == 'k' || piece == 'K') {
        return true;
    }
    if (piece == 's') {
        return to_sq < from_sq;
    }
    if (piece == 'S') {
        return to_sq > from_sq;
    }
    return false;
}

static bool adjacent_square(int from_sq, int to_sq) {
    for (int i = 0; i < 4; ++i) {
        const int adj = k_adjacent[from_sq][i];
        if (adj == 0) {
            break;
        }
        if (adj == to_sq) {
            return true;
        }
    }
    return false;
}

static bool find_jump(int from_sq, int land_sq, int *cap_sq) {
    for (int i = 0; i < 4; ++i) {
        const JumpPair pair = k_jumps[from_sq][i];
        if (pair.land == 0) {
            break;
        }
        if (pair.land == land_sq) {
            if (cap_sq) {
                *cap_sq = pair.cap;
            }
            return true;
        }
    }
    return false;
}

static int generate_for_square(
    const FenState *state,
    int from_sq,
    char moves[][ASCENT_MAX_MOVE_LEN],
    int max_moves,
    int move_count,
    bool captures_only
) {
    const char piece = state->board[from_sq];
    if (piece == PLAY_EMPTY) {
        return move_count;
    }

    for (int j = 0; j < 4; ++j) {
        const JumpPair pair = k_jumps[from_sq][j];
        if (pair.land == 0) {
            break;
        }
        if (!direction_ok(piece, from_sq, pair.land)) {
            continue;
        }
        if (!square_valid(pair.cap) || !square_valid(pair.land)) {
            continue;
        }
        if (state->board[pair.land] != PLAY_EMPTY) {
            continue;
        }
        if (!pieces_opposite(piece, state->board[pair.cap])) {
            continue;
        }

        if (move_count < max_moves) {
            snprintf(moves[move_count], ASCENT_MAX_MOVE_LEN, "%d-%d", from_sq, pair.land);
            move_count++;
        }
    }

    if (captures_only) {
        return move_count;
    }

    for (int i = 0; i < 4; ++i) {
        const int to_sq = k_adjacent[from_sq][i];
        if (to_sq == 0) {
            break;
        }
        if (!direction_ok(piece, from_sq, to_sq)) {
            continue;
        }
        if (state->board[to_sq] != PLAY_EMPTY) {
            continue;
        }

        if (move_count < max_moves) {
            snprintf(moves[move_count], ASCENT_MAX_MOVE_LEN, "%d-%d", from_sq, to_sq);
            move_count++;
        }
    }

    return move_count;
}

int play_generate_moves_from_fen(
    const char *fen,
    char moves[][ASCENT_MAX_MOVE_LEN],
    int max_moves
) {
    if (!fen || !moves || max_moves <= 0) {
        return 0;
    }

    FenState state;
    if (!play_parse_fen(fen, &state)) {
        return 0;
    }

    int move_count = 0;
    bool found_capture = false;
    char capture_moves[ASCENT_MAX_MOVES][ASCENT_MAX_MOVE_LEN];

    if (state.jumper >= 1 && state.jumper <= PLAY_NUM_SQUARES) {
        const char jumping_piece = state.board[state.jumper];
        if (jumping_piece == PLAY_EMPTY || !piece_matches_side(jumping_piece, state.side_b)) {
            if (max_moves > 0) {
                strncpy(moves[0], "*", ASCENT_MAX_MOVE_LEN - 1);
                moves[0][ASCENT_MAX_MOVE_LEN - 1] = '\0';
                return 1;
            }
            return 0;
        }

        move_count = generate_for_square(&state, state.jumper, moves, max_moves, 0, true);
        if (move_count == 0 && max_moves > 0) {
            strncpy(moves[0], "*", ASCENT_MAX_MOVE_LEN - 1);
            moves[0][ASCENT_MAX_MOVE_LEN - 1] = '\0';
            return 1;
        }
        return move_count;
    }

    for (int sq = 1; sq <= PLAY_NUM_SQUARES; ++sq) {
        if (!piece_matches_side(state.board[sq], state.side_b)) {
            continue;
        }
        const int before = move_count;
        move_count = generate_for_square(&state, sq, capture_moves, ASCENT_MAX_MOVES, move_count, true);
        if (move_count > before) {
            found_capture = true;
        }
    }

    if (found_capture) {
        const int count = move_count < max_moves ? move_count : max_moves;
        for (int i = 0; i < count; ++i) {
            strncpy(moves[i], capture_moves[i], ASCENT_MAX_MOVE_LEN - 1);
            moves[i][ASCENT_MAX_MOVE_LEN - 1] = '\0';
        }
        return count;
    }

    move_count = 0;
    for (int sq = 1; sq <= PLAY_NUM_SQUARES; ++sq) {
        if (!piece_matches_side(state.board[sq], state.side_b)) {
            continue;
        }
        move_count = generate_for_square(&state, sq, moves, max_moves, move_count, false);
    }

    return move_count;
}

static char promote_piece(char piece, int land_sq) {
    if (land_sq <= 4 || land_sq >= 29) {
        if (piece == 's') {
            return 'k';
        }
        if (piece == 'S') {
            return 'K';
        }
    }
    return piece;
}

bool play_make_move_from_fen(const char *fen, const char *move, char *out_fen, size_t out_fen_len) {
    if (!fen || !move || !out_fen || out_fen_len == 0) {
        return false;
    }

    FenState state;
    if (!play_parse_fen(fen, &state)) {
        return false;
    }

    if (strcmp(move, "*") == 0) {
        state.jumper = -1;
        state.side_b = !state.side_b;
        state.halfmove++;
        write_fen(&state, out_fen, out_fen_len);
        return true;
    }

    int from_sq = 0;
    int to_sq = 0;
    if (sscanf(move, "%d-%d", &from_sq, &to_sq) != 2) {
        return false;
    }
    if (!square_valid(from_sq) || !square_valid(to_sq)) {
        return false;
    }

    const char piece = state.board[from_sq];
    if (piece == PLAY_EMPTY) {
        return false;
    }

    int cap_sq = 0;
    const bool jump_shape = find_jump(from_sq, to_sq, &cap_sq);
    const bool is_jump = jump_shape &&
        square_valid(cap_sq) &&
        pieces_opposite(piece, state.board[cap_sq]) &&
        state.board[to_sq] == PLAY_EMPTY;

    if (is_jump) {
        state.board[cap_sq] = PLAY_EMPTY;
        state.board[to_sq] = promote_piece(piece, to_sq);
        state.board[from_sq] = PLAY_EMPTY;
        state.jumper = to_sq;
        state.halfmove = 0;
    } else {
        if (state.board[to_sq] != PLAY_EMPTY || !adjacent_square(from_sq, to_sq)) {
            return false;
        }
        if (!direction_ok(piece, from_sq, to_sq)) {
            return false;
        }

        state.board[to_sq] = promote_piece(piece, to_sq);
        state.board[from_sq] = PLAY_EMPTY;
        state.jumper = -1;
        state.side_b = !state.side_b;
        state.halfmove++;
    }

    write_fen(&state, out_fen, out_fen_len);
    return true;
}

void play_init(PlayState *state) {
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    strncpy(state->fen, ASCENT_STARTING_FEN, sizeof(state->fen) - 1);
}

bool play_set_fen(PlayState *state, const char *fen) {
    if (!state || !fen || fen[0] == '\0') {
        return false;
    }

    char buffer[ASCENT_MAX_FEN_LEN];
    strncpy(buffer, fen, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    char *moves_token = strstr(buffer, " moves");
    if (moves_token) {
        *moves_token = '\0';
    }

    strncpy(state->fen, buffer, sizeof(state->fen) - 1);
    state->fen[sizeof(state->fen) - 1] = '\0';
    state->ply = 0;
    state->last_move[0] = '\0';
    return true;
}

const char *play_get_fen(const PlayState *state) {
    return state ? state->fen : ASCENT_STARTING_FEN;
}

void play_copy_state(const PlayState *src, PlayState *dst) {
    if (!src || !dst) {
        return;
    }
    memcpy(dst, src, sizeof(*dst));
}

bool play_make_move(const PlayState *state, const char *move, PlayState *out) {
    if (!state || !out || !move) {
        return false;
    }

    char next_fen[ASCENT_MAX_FEN_LEN];
    if (!play_make_move_from_fen(state->fen, move, next_fen, sizeof(next_fen))) {
        return false;
    }

    play_copy_state(state, out);
    strncpy(out->fen, next_fen, sizeof(out->fen) - 1);
    out->fen[sizeof(out->fen) - 1] = '\0';
    out->ply = state->ply + 1;
    strncpy(out->last_move, move, sizeof(out->last_move) - 1);
    out->last_move[sizeof(out->last_move) - 1] = '\0';
    return true;
}

int play_side_to_move(const PlayState *state) {
    if (!state) {
        return 0;
    }

    const char *fen = state->fen;
    const char *space = strchr(fen, ' ');
    if (!space) {
        return 0;
    }
    while (*space == ' ') {
        space++;
    }
    return (*space == 'b') ? 0 : 1;
}

int play_generate_moves(
    const PlayState *state,
    char moves[][ASCENT_MAX_MOVE_LEN],
    int max_moves
) {
    if (!state) {
        return 0;
    }
    return play_generate_moves_from_fen(state->fen, moves, max_moves);
}

Score play_evaluate_from_fen(const char *fen) {
    PlayParsedFen parsed;
    if (!play_parse_fen(fen, &parsed)) {
        return 0;
    }

    Score total = 0;
    for (int sq = 1; sq <= PLAY_NUM_SQUARES; ++sq) {
        total += play_piece_weight(parsed.board[sq]);
    }
    return total;
}

Score evaluate_position(const PlayState *state) {
    if (!state) {
        return 0;
    }
    return play_evaluate_from_fen(state->fen);
}
