#ifndef SHELL_H
#define SHELL_H

#include "types.h"

#define MAX_ARGS 256
#define MAX_TOKENS 1024
#define LINE_MAX 4096
#define PROMPT_MAX 512

typedef struct {
    char **env;
    char **vars;
    size_t nvars;
    size_t var_cap;
    int last_status;
    int restricted;
    int interactive;
    char *user_switch;
} shell_t;

void shell_init(shell_t *sh, char **env);
void shell_loop(shell_t *sh);
int shell_run_cmd(shell_t *sh, const char *line);
const char *shell_getenv(shell_t *sh, const char *name);
int shell_setenv(shell_t *sh, const char *name, const char *value);
void shell_unsetenv(shell_t *sh, const char *name);
const char *shell_getvar(shell_t *sh, const char *name);
void shell_setvar(shell_t *sh, const char *name, const char *value);
void shell_print_prompt(shell_t *sh);

#endif
