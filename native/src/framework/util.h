#ifndef ASCENT_UTIL_H
#define ASCENT_UTIL_H

#include <stdbool.h>

char *ascent_strtok(char *str, const char *delim, char **saveptr);
void ascent_trim(char *text);
bool ascent_starts_with(const char *text, const char *prefix);

#endif
