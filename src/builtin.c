#include "builtin.h"
#include "exec.h"
#include "string.h"
#include "stdio.h"
#include "syscall.h"
#include "malloc.h"

static int path_under(const char *path, const char *prefix)
{
    size_t plen = strlen(prefix);
    if (strncmp(path, prefix, plen) != 0)
        return 0;
    return path[plen] == '\0' || path[plen] == '/';
}

int builtin_cd(shell_t *sh, char **argv)
{
    const char *dir = argv[1] ? argv[1] : shell_getenv(sh, "HOME");
    if (!dir)
    {
        puts("cd: HOME not set");
        return -1;
    }

    if (sh->restricted)
    {
        const char *home = shell_getenv(sh, "HOME");
        if (!home)
        {
            puts("cd: restricted: HOME not set");
            return -1;
        }
        char *orig = malloc(4096);
        if (!orig || sys_getcwd(orig, 4096) < 0)
        {
            free(orig);
            return -1;
        }
        if (sys_chdir(dir) < 0)
        {
            free(orig);
            printf("cd: %s: No such file or directory\n", dir);
            return -1;
        }
        char *resolved = malloc(4096);
        if (!resolved)
        {
            sys_chdir(orig);
            free(orig);
            return -1;
        }
        if (sys_getcwd(resolved, 4096) < 0)
        {
            sys_chdir(orig);
            free(resolved);
            free(orig);
            return -1;
        }
        if (!path_under(resolved, home))
        {
            sys_chdir(orig);
            printf("cd: restricted: cannot leave %s\n", home);
            free(resolved);
            free(orig);
            return -1;
        }
        free(resolved);
        free(orig);
    }
    else
    {
        if (sys_chdir(dir) < 0)
        {
            printf("cd: %s: No such file or directory\n", dir);
            return -1;
        }
    }

    char *pwd = malloc(4096);
    if (pwd && sys_getcwd(pwd, 4096) > 0)
        shell_setenv(sh, "PWD", pwd);
    free(pwd);
    return 0;
}

int builtin_echo(shell_t *sh, char **argv)
{
    (void)sh;
    for (int i = 1; argv[i]; i++)
    {
        if (i > 1)
            putchar(' ');
        printf(argv[i]);
    }
    putchar('\n');
    return 0;
}

int builtin_exit(shell_t *sh, char **argv)
{
    int code = 0;
    if (argv[1])
    {
        const char *s = argv[1];
        while (*s >= '0' && *s <= '9')
            code = code * 10 + (*s++ - '0');
    }
    sh->last_status = code;
    sys_exit(code);
}

int builtin_env(shell_t *sh, char **argv)
{
    (void)argv;
    for (size_t i = 0; i < sh->nvars; i += 2)
    {
        if (sh->vars[i] && sh->vars[i + 1])
            printf("%s=%s\n", sh->vars[i], sh->vars[i + 1]);
    }
    for (char **e = sh->env; e && *e; e++)
        puts(*e);
    return 0;
}

int builtin_set(shell_t *sh, char **argv)
{
    (void)argv;
    for (size_t i = 0; i < sh->nvars; i += 2)
    {
        if (sh->vars[i] && sh->vars[i + 1])
            printf("%s=%s\n", sh->vars[i], sh->vars[i + 1]);
    }
    for (char **e = sh->env; e && *e; e++)
        puts(*e);
    return 0;
}

#define SETENV_VAL_MAX 64

__attribute__((noinline))
static int do_setenv_val(shell_t *sh, const char *name, const char *val)
{
    char val_buf[SETENV_VAL_MAX];
    strcpy(val_buf, val);
    return shell_setenv(sh, name, val_buf);
}

int builtin_setenv_cmd(shell_t *sh, char **argv)
{
    if (!argv[1])
    {
        puts("setenv: name required");
        return -1;
    }
    const char *val = argv[2] ? argv[2] : "";
    return do_setenv_val(sh, argv[1], val) < 0 ? -1 : 0;
}

int builtin_unsetenv(shell_t *sh, char **argv)
{
    if (!argv[1])
    {
        puts("unsetenv: name required");
        return -1;
    }
    shell_unsetenv(sh, argv[1]);
    return 0;
}

int builtin_alias(shell_t *sh, char **argv)
{
    (void)sh;
    if (!argv[1])
        return 0;
    return 0;
}

int builtin_unalias(shell_t *sh, char **argv)
{
    (void)sh;
    if (!argv[1])
    {
        puts("unalias: name required");
        return -1;
    }
    return 0;
}

int builtin_true(shell_t *sh, char **argv)
{
    (void)sh;
    (void)argv;
    return 0;
}

int builtin_false(shell_t *sh, char **argv)
{
    (void)sh;
    (void)argv;
    return 1;
}

int builtin_history(shell_t *sh, char **argv)
{
    (void)sh;
    (void)argv;
    return 0;
}

int builtin_type(shell_t *sh, char **argv)
{
    if (!argv[1])
        return 0;
    if (is_builtin(argv[1]))
    {
        printf("%s is a shell builtin\n", argv[1]);
        return 0;
    }
    char *path = find_in_path(sh, argv[1]);
    if (path)
    {
        printf("%s is %s\n", argv[1], path);
        free(path);
        return 0;
    }
    printf("type: %s: not found\n", argv[1]);
    return -1;
}

static int (*builtin_fn[])(shell_t *, char **) = {
    builtin_cd, builtin_echo, builtin_exit, builtin_env, builtin_set,
    builtin_setenv_cmd, builtin_unsetenv, builtin_alias, builtin_unalias,
    builtin_true, builtin_false, builtin_history, builtin_type
};
static const char *builtin_name[] = {
    "cd", "echo", "exit", "env", "set", "setenv", "unsetenv",
    "alias", "unalias", "true", "false", "history", "type"
};
#define NBUILTIN (sizeof(builtin_name) / sizeof(builtin_name[0]))

int is_builtin(const char *name)
{
    for (size_t i = 0; i < NBUILTIN; i++)
    {
        if (strcmp(builtin_name[i], name) == 0)
            return 1;
    }
    return 0;
}

int run_builtin(shell_t *sh, char **argv)
{
    if (!argv[0])
        return 0;
    for (size_t i = 0; i < NBUILTIN; i++)
    {
        if (strcmp(builtin_name[i], argv[0]) == 0)
        {
            int ret = builtin_fn[i](sh, argv);
            sh->last_status = ret;
            return 1;
        }
    }
    return 0;
}
