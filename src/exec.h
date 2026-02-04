#ifndef EXEC_H
#define EXEC_H

#include "shell.h"

int exec_cmd(shell_t *sh, char **argv, int in_fd, int out_fd);
char *find_in_path(shell_t *sh, const char *name);

#endif
