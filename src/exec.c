#include "exec.h"
#include "builtin.h"
#include "string.h"
#include "stdio.h"
#include "syscall.h"
#include "malloc.h"

#define PATH_MAX 4096

char *find_in_path(shell_t *sh, const char *name)
{
    if (strchr(name, '/'))
    {
        int fd = sys_open(name, O_RDONLY, 0);
        if (fd >= 0)
        {
            sys_close(fd);
            char *p = malloc(strlen(name) + 1);
            if (p)
                strcpy(p, name);
            return p;
        }
        return NULL;
    }

    const char *path = shell_getenv(sh, "PATH");
    if (!path)
        return NULL;

    char *path_copy = malloc(strlen(path) + 1);
    if (!path_copy)
        return NULL;
    strcpy(path_copy, path);

    char *dir = path_copy;
    for (;;)
    {
        char *colon = strchr(dir, ':');
        if (colon)
            *colon = '\0';

        size_t dlen = strlen(dir);
        if (dlen == 0)
            dlen = 1;
        if (dlen == 1 && dir[0] == '\0')
            dir = ".";

        size_t nlen = strlen(name);
        if (dlen + 2 + nlen + 1 > PATH_MAX)
        {
            if (colon)
                dir = colon + 1;
            else
                break;
            continue;
        }

        char *full = malloc(dlen + 2 + nlen + 1);
        if (!full)
        {
            free(path_copy);
            return NULL;
        }
        strcpy(full, dir[0] ? dir : ".");
        dlen = strlen(full);
        if (dlen > 0 && full[dlen - 1] != '/')
        {
            full[dlen++] = '/';
            full[dlen] = '\0';
        }
        strcpy(full + dlen, name);

        int fd = sys_open(full, O_RDONLY, 0);
        if (fd >= 0)
        {
            sys_close(fd);
            free(path_copy);
            return full;
        }
        free(full);
        if (!colon)
            break;
        dir = colon + 1;
    }
    free(path_copy);
    return NULL;
}

static void build_env(shell_t *sh, char **env_out, size_t out_max)
{
    size_t n = 0;
    for (char **e = sh->env; e && *e && n < out_max - 1; e++)
        env_out[n++] = *e;

    for (size_t i = 0; i < sh->nvars && n < out_max - 1; i += 2)
    {
        if (sh->vars[i] && sh->vars[i + 1])
        {
            size_t nlen = strlen(sh->vars[i]);
            size_t vlen = strlen(sh->vars[i + 1]);
            size_t entry_size = nlen + 1 + vlen + 1;
            char *entry = malloc(entry_size);
            if (entry)
            {
                strcpy(entry, sh->vars[i]);
                entry[nlen] = '=';
                strcpy(entry + nlen + 1, sh->vars[i + 1]);
                env_out[n++] = entry;
            }
        }
    }
    env_out[n] = NULL;
}

int exec_cmd(shell_t *sh, char **argv, int in_fd, int out_fd)
{
    if (!argv || !argv[0])
        return -1;

    if (sh->restricted && argv[0][0] == '/')
    {
        if (in_fd != STDIN_FILENO)
            sys_close(in_fd);
        if (out_fd != STDOUT_FILENO)
            sys_close(out_fd);
        printf("%s: restricted: path with / disabled\n", argv[0]);
        return 127;
    }

    if (is_builtin(argv[0]))
    {
        if (in_fd != STDIN_FILENO)
        {
            sys_dup2(in_fd, STDIN_FILENO);
            sys_close(in_fd);
        }
        if (out_fd != STDOUT_FILENO)
        {
            sys_dup2(out_fd, STDOUT_FILENO);
            sys_close(out_fd);
        }
        if (run_builtin(sh, argv))
            return sh->last_status;
        return 0;
    }

    char *path = find_in_path(sh, argv[0]);
    if (!path)
    {
        if (in_fd != STDIN_FILENO)
            sys_close(in_fd);
        if (out_fd != STDOUT_FILENO)
            sys_close(out_fd);
        printf("%s: command not found\n", argv[0]);
        return 127;
    }

    pid_t pid = sys_fork();
    if (pid < 0)
    {
        free(path);
        if (in_fd != STDIN_FILENO)
            sys_close(in_fd);
        if (out_fd != STDOUT_FILENO)
            sys_close(out_fd);
        return -1;
    }

    if (pid == 0)
    {
        if (in_fd != STDIN_FILENO)
        {
            sys_dup2(in_fd, STDIN_FILENO);
            sys_close(in_fd);
        }
        if (out_fd != STDOUT_FILENO)
        {
            sys_dup2(out_fd, STDOUT_FILENO);
            sys_close(out_fd);
        }
        char *env[512];
        build_env(sh, env, 512);
        sys_execve(path, argv, env);
        sys_exit(126);
    }

    free(path);
    if (in_fd != STDIN_FILENO)
        sys_close(in_fd);
    if (out_fd != STDOUT_FILENO)
        sys_close(out_fd);

    int wstatus = 0;
    sys_wait4(pid, &wstatus, 0, NULL);
    if (wstatus & 0xFF)
        return 128 + (wstatus & 0x7F);
    return (wstatus >> 8) & 0xFF;
}
