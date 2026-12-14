#ifndef LEXER_H
#define LEXER_H

#include "util.h"

typedef struct {
    char *kind;     /* SHURO, IDENTIFIER, NUMBER, PLUS and so on */
    char *text;     /* exactly what was in the file */
    long long value;  /* the number behind a number or a character */
    char *word;     /* the text inside a string, escapes undone */
    int line;
    int col;
} Token;

List *scan(const char *source, List *errors);
void write_tokens(List *tokens, const char *path);
const char *group_of(const char *kind);
int is_type_word(const char *kind);

#endif
