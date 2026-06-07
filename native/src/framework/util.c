#include "util.h"

#include <string.h>

#if defined(_MSC_VER)
#define ascent_strtok_impl strtok_s
#else
#define ascent_strtok_impl strtok_r
#endif

char *ascent_strtok(char *str, const char *delim, char **saveptr) {
    return ascent_strtok_impl(str, delim, saveptr);
}

void ascent_trim(char *text) {
    if (!text) {
        return;
    }

    size_t len = strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r' || text[len - 1] == ' ' || text[len - 1] == '\t')) {
        text[--len] = '\0';
    }

    size_t start = 0;
    while (text[start] == ' ' || text[start] == '\t') {
        start++;
    }
    if (start > 0) {
        memmove(text, text + start, strlen(text + start) + 1);
    }
}

bool ascent_starts_with(const char *text, const char *prefix) {
    return strncmp(text, prefix, strlen(prefix)) == 0;
}
