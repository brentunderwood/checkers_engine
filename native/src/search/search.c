#include "ascent/search/search.h"
#include "ascent/play/play.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

static volatile bool g_search_stopped = false;
static uint64_t g_nodes = 0;

static int64_t now_ms(void) {
#ifdef _WIN32
    return (int64_t)GetTickCount64();
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
#endif
}

static int compare_lines_desc(const void *a, const void *b) {
    const SearchLine *la = (const SearchLine *)a;
    const SearchLine *lb = (const SearchLine *)b;
    if (la->score_cp > lb->score_cp) {
        return -1;
    }
    if (la->score_cp < lb->score_cp) {
        return 1;
    }
    return 0;
}

static int compare_lines_asc(const void *a, const void *b) {
    return -compare_lines_desc(a, b);
}

static void append_move(char *pv, size_t pv_size, const char *move) {
    if (!pv || pv_size == 0 || !move || move[0] == '\0') {
        return;
    }
    if (pv[0] != '\0') {
        strncat(pv, " ", pv_size - strlen(pv) - 1);
    }
    strncat(pv, move, pv_size - strlen(pv) - 1);
}

/*
 * Core negamax search with alpha-beta pruning.
 * Pruning hooks (LMR, null move, futility, TT) are stubbed for incremental porting
 * from Stockfish-style search.
 */
static Score alpha_beta(
    const PlayState *play,
    int depth,
    int alpha,
    int beta,
    int ply,
    SearchLimits *limits,
    char *pv,
    size_t pv_size
) {
    if (g_search_stopped || limits->stopped) {
        return evaluate_position(play);
    }

    if (depth <= 0) {
        return evaluate_position(play);
    }

    /* TODO(search): transposition table probe/store. */

    char moves[ASCENT_MAX_MOVES][ASCENT_MAX_MOVE_LEN];
    const int move_count = play_generate_moves(play, moves, ASCENT_MAX_MOVES);
    if (move_count <= 0) {
        return -ASCENT_SCORE_MATE + ply;
    }

    /*
     * TODO(search): null-move pruning (often disabled in endgames / zugzwang-heavy games).
     * if (depth >= 3 && !in_endgame && !limits->stopped) { ... }
     */

    Score best_score = ASCENT_SCORE_NONE;
    char best_move[ASCENT_MAX_MOVE_LEN] = {0};
    char child_pv[ASCENT_MAX_PV_LEN] = {0};

    for (int move_index = 0; move_index < move_count; ++move_index) {
        PlayState child;
        if (!play_make_move(play, moves[move_index], &child)) {
            continue;
        }

        int reduction = 0;
        /* Late move reduction — deepen incrementally as pruning is tuned. */
        if (move_index >= 3 && depth >= 4) {
            reduction = 1;
        }

        g_nodes++;
        child_pv[0] = '\0';
        const Score score = -alpha_beta(
            &child,
            depth - 1 - reduction,
            -beta,
            -alpha,
            ply + 1,
            limits,
            child_pv,
            sizeof(child_pv)
        );

        if (best_score == ASCENT_SCORE_NONE || score > best_score) {
            best_score = score;
            strncpy(best_move, moves[move_index], sizeof(best_move) - 1);
            best_move[sizeof(best_move) - 1] = '\0';

            if (pv && pv_size > 0) {
                pv[0] = '\0';
                append_move(pv, pv_size, moves[move_index]);
                append_move(pv, pv_size, child_pv);
            }
        }

        if (score > alpha) {
            alpha = score;
        }
        if (alpha >= beta) {
            /* Beta cutoff (fail-high). */
            break;
        }
    }

    /*
     * TODO(search): futility pruning before child expansion at shallow depth.
     */

    (void)best_move;
    return best_score == ASCENT_SCORE_NONE ? evaluate_position(play) : best_score;
}

void search_init(void) {
    g_search_stopped = false;
    g_nodes = 0;
}

void search_stop(void) {
    g_search_stopped = true;
}

SearchResult search_analyze(
    const PlayState *play,
    SearchLimits limits,
    int max_multipv,
    SearchInfoCallback on_info,
    void *userdata
) {
    SearchResult result;
    memset(&result, 0, sizeof(result));

    if (max_multipv < 1) {
        max_multipv = 1;
    }
    if (max_multipv > ASCENT_MAX_MULTIPV) {
        max_multipv = ASCENT_MAX_MULTIPV;
    }

    g_search_stopped = false;
    limits.stopped = false;
    g_nodes = 0;

    char legal_moves[ASCENT_MAX_MOVES][ASCENT_MAX_MOVE_LEN];
    const int move_count = play_generate_moves(play, legal_moves, ASCENT_MAX_MOVES);
    if (move_count <= 0) {
        return result;
    }

    const int side = play_side_to_move(play);
    const int target_depth = limits.depth > 0 ? limits.depth : (limits.infinite ? 64 : 8);
    const int64_t start_ms = now_ms();
    const int64_t deadline_ms = limits.movetime_ms > 0 ? start_ms + limits.movetime_ms : INT64_MAX;
    const int lines_to_emit = move_count < max_multipv ? move_count : max_multipv;

    for (int depth = 1; depth <= target_depth; ++depth) {
        if (g_search_stopped || limits.stopped) {
            break;
        }
        if (limits.movetime_ms > 0 && now_ms() >= deadline_ms) {
            break;
        }

        result.line_count = 0;
        for (int i = 0; i < move_count; ++i) {
            PlayState child;
            if (!play_make_move(play, legal_moves[i], &child)) {
                continue;
            }

            char pv[ASCENT_MAX_PV_LEN] = {0};
            const Score score = alpha_beta(
                &child,
                depth - 1,
                -ASCENT_SCORE_MATE,
                ASCENT_SCORE_MATE,
                1,
                &limits,
                pv,
                sizeof(pv)
            );

            SearchLine *line = &result.lines[result.line_count++];
            line->multipv = result.line_count;
            line->depth = depth;
            line->nodes = g_nodes;
            line->time_ms = (int)(now_ms() - start_ms);
            line->score_is_mate = false;
            line->mate = 0;
            line->score_cp = score;
            strncpy(line->root_move, legal_moves[i], sizeof(line->root_move) - 1);
            line->root_move[sizeof(line->root_move) - 1] = '\0';

            line->pv[0] = '\0';
            append_move(line->pv, sizeof(line->pv), legal_moves[i]);
            append_move(line->pv, sizeof(line->pv), pv);
        }

        if (result.line_count == 0) {
            break;
        }

        qsort(
            result.lines,
            (size_t)result.line_count,
            sizeof(SearchLine),
            side == 0 ? compare_lines_desc : compare_lines_asc
        );

        for (int i = 0; i < result.line_count; ++i) {
            result.lines[i].multipv = i + 1;
        }

        for (int i = 0; i < lines_to_emit && i < result.line_count; ++i) {
            if (on_info) {
                on_info(&result.lines[i], userdata);
            }
        }

        if (!limits.infinite && limits.depth > 0 && depth >= limits.depth) {
            break;
        }
    }

    if (result.line_count > 0) {
        result.has_best_move = true;
        strncpy(result.best_move, result.lines[0].root_move, sizeof(result.best_move) - 1);
        result.best_move[sizeof(result.best_move) - 1] = '\0';
    }

    return result;
}
