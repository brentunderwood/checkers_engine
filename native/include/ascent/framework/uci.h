#ifndef ASCENT_FRAMEWORK_UCI_H
#define ASCENT_FRAMEWORK_UCI_H

#include "engine.h"

typedef struct UciContext {
    AscentEngine engine;
    void (*write_line)(const char *line, void *userdata);
    void *write_userdata;
    SearchInfoCallback active_info;
    void *active_info_userdata;
} UciContext;

void uci_init(UciContext *ctx);
void uci_loop(UciContext *ctx, int (*read_line)(char *buf, int max_len, void *userdata), void *read_userdata);

int checkers_engine_embedded_main(
    int (*read_line)(char *buf, int max_len, void *userdata),
    void (*write_line)(const char *line, void *userdata),
    void *userdata
);

#endif
