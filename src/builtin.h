#ifndef BUILTIN_H
#define BUILTIN_H

#include "shell.h"

int builtin_cd(shell_t *sh, char **argv);
int builtin_echo(shell_t *sh, char **argv);
int builtin_exit(shell_t *sh, char **argv);
int builtin_env(shell_t *sh, char **argv);
int builtin_set(shell_t *sh, char **argv);
int builtin_setenv_cmd(shell_t *sh, char **argv);
int builtin_unsetenv(shell_t *sh, char **argv);
int builtin_alias(shell_t *sh, char **argv);
int builtin_unalias(shell_t *sh, char **argv);
int builtin_true(shell_t *sh, char **argv);
int builtin_false(shell_t *sh, char **argv);
int builtin_history(shell_t *sh, char **argv);
int builtin_type(shell_t *sh, char **argv);

int is_builtin(const char *name);
int run_builtin(shell_t *sh, char **argv);

#endif
