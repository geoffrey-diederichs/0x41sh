#ifndef PARSE_H
#define PARSE_H

#include "types.h"
#include "shell.h"

typedef enum {
    T_WORD,
    T_PIPE,
    T_SEMI,
    T_AND,
    T_OR,
    T_LREDIR,
    T_RREDIR,
    T_APPEND,
    T_HEREDOC,
    T_EOF
} token_type_t;

typedef struct {
    token_type_t type;
    char *value;
    size_t len;
} token_t;

typedef struct {
    token_t *tokens;
    size_t n;
    size_t cap;
    size_t pos;
} token_list_t;

int parse_line(shell_t *sh, const char *line, token_list_t *out);
char *expand_string(shell_t *sh, const char *s);
void token_list_free(token_list_t *tl);
token_t *token_next(token_list_t *tl);
token_t *token_peek(token_list_t *tl);

#endif
