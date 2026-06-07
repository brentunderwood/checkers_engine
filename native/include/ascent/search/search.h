#ifndef ASCENT_SEARCH_H
#define ASCENT_SEARCH_H

#include "../framework/types.h"
#include "../play/play.h"

typedef void (*SearchInfoCallback)(const SearchLine *line, void *userdata);

void search_init(void);
void search_stop(void);

SearchResult search_analyze(
    const PlayState *play,
    SearchLimits limits,
    int max_multipv,
    SearchInfoCallback on_info,
    void *userdata
);

#endif
