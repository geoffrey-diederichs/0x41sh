#include "shell.h"
#include "parse.h"
#include "exec.h"
#include "string.h"
#include "stdio.h"
#include "syscall.h"
#include "malloc.h"

#define VAR_CAP_INIT 32

static int is_assignment(const char *word)
{
    const char *eq = strchr(word, '=');
    if (!eq || eq == word)
        return 0;
    for (const char *p = word; p != eq; p++)
    {
        char c = *p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
            continue;
        if (p > word && c >= '0' && c <= '9')
            continue;
        return 0;
    }
    return 1;
}

void shell_init(shell_t *sh, char **env)
{
    sh->env = env;
    sh->vars = malloc(VAR_CAP_INIT * 2 * sizeof(char *));
    sh->nvars = 0;
    sh->var_cap = sh->vars ? VAR_CAP_INIT : 0;
    sh->last_status = 0;
    sh->restricted = 0;
    sh->interactive = 1;
    sh->user_switch = NULL;

    if (sh->vars)
    {
        for (size_t i = 0; i < VAR_CAP_INIT * 2; i++)
            sh->vars[i] = NULL;
    }
    if (!shell_getenv(sh, "PWD"))
    {
        char *cwd = malloc(4096);
        if (cwd && sys_getcwd(cwd, 4096) > 0)
            shell_setenv(sh, "PWD", cwd);
        free(cwd);
    }
}

const char *shell_getenv(shell_t *sh, const char *name)
{
    size_t nlen = strlen(name);
    for (char **e = sh->env; e && *e; e++)
    {
        if (strncmp(*e, name, nlen) == 0 && (*e)[nlen] == '=')
            return *e + nlen + 1;
    }
    return NULL;
}

int shell_setenv(shell_t *sh, const char *name, const char *value)
{
    size_t nlen = strlen(name);
    size_t vlen = strlen(value);

    for (size_t i = 0; i < sh->nvars; i += 2)
    {
        if (sh->vars[i] && strcmp(sh->vars[i], name) == 0)
        {
            char *newval = malloc(vlen + 1);
            if (!newval)
                return -1;
            strcpy(newval, value);
            free(sh->vars[i + 1]);
            sh->vars[i + 1] = newval;
            return 0;
        }
    }

    if (sh->nvars >= sh->var_cap * 2)
    {
        size_t new_cap = sh->var_cap * 2;
        char **new_v = realloc(sh->vars, new_cap * 2 * sizeof(char *));
        if (!new_v)
            return -1;
        sh->vars = new_v;
        sh->var_cap = new_cap;
    }

    char *n = malloc(nlen + 1);
    char *v = malloc(vlen + 1);
    if (!n || !v)
    {
        free(n);
        free(v);
        return -1;
    }
    strcpy(n, name);
    strcpy(v, value);
    sh->vars[sh->nvars++] = n;
    sh->vars[sh->nvars++] = v;
    return 0;
}

void shell_unsetenv(shell_t *sh, const char *name)
{
    for (size_t i = 0; i < sh->nvars; i += 2)
    {
        if (sh->vars[i] && strcmp(sh->vars[i], name) == 0)
        {
            free(sh->vars[i]);
            free(sh->vars[i + 1]);
            sh->vars[i] = sh->vars[sh->nvars - 2];
            sh->vars[i + 1] = sh->vars[sh->nvars - 1];
            sh->nvars -= 2;
            return;
        }
    }
}

const char *shell_getvar(shell_t *sh, const char *name)
{
    for (size_t i = 0; i < sh->nvars; i += 2)
    {
        if (sh->vars[i] && strcmp(sh->vars[i], name) == 0)
            return sh->vars[i + 1];
    }
    return NULL;
}

void shell_setvar(shell_t *sh, const char *name, const char *value)
{
    shell_setenv(sh, name, value);
}

struct utsname {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
    char domainname[65];
};

void shell_print_prompt(shell_t *sh)
{
    const char *user = shell_getvar(sh, "USER");
    if (!user)
        user = shell_getenv(sh, "USER");
    if (!user)
        user = "user";

    const char *host = shell_getvar(sh, "HOSTNAME");
    if (!host)
        host = shell_getenv(sh, "HOSTNAME");
    if (!host)
    {
        struct utsname u;
        if (sys_uname(&u) >= 0)
            host = u.nodename;
        else
            host = "localhost";
    }

    const char *pwd = shell_getvar(sh, "PWD");
    if (!pwd)
        pwd = shell_getenv(sh, "PWD");
    if (!pwd)
        pwd = "/";

    printf("[%s@%s] %s > ", user, host, pwd);
}

static int collect_argv(token_list_t *tl, char **argv, size_t max_args,
                       int *in_fd, int *out_fd, char **in_file, char **out_file, int *append)
{
    size_t argc = 0;
    *in_fd = STDIN_FILENO;
    *out_fd = STDOUT_FILENO;
    *in_file = *out_file = NULL;
    *append = 0;
    token_t *t;

    while ((t = token_peek(tl)) != NULL
           && t->type != T_EOF && t->type != T_PIPE && t->type != T_SEMI
           && t->type != T_AND && t->type != T_OR)
    {
        if (t->type == T_WORD)
        {
            if (argc >= max_args - 1)
                break;
            argv[argc++] = t->value;
            token_next(tl);
            continue;
        }
        if (t->type == T_LREDIR)
        {
            token_next(tl);
            t = token_next(tl);
            if (t && t->type == T_WORD && t->value)
                *in_file = t->value;
            continue;
        }
        if (t->type == T_RREDIR)
        {
            token_next(tl);
            t = token_next(tl);
            if (t && t->type == T_WORD && t->value)
            {
                *out_file = t->value;
                *append = 0;
            }
            continue;
        }
        if (t->type == T_APPEND)
        {
            token_next(tl);
            t = token_next(tl);
            if (t && t->type == T_WORD && t->value)
            {
                *out_file = t->value;
                *append = 1;
            }
            continue;
        }
        token_next(tl);
    }
    argv[argc] = NULL;
    return (int)argc;
}

static int run_one(shell_t *sh, token_list_t *tl, int pipe_stdin, int pipe_stdout, int *done)
{
    char *argv[MAX_ARGS];
    int in_fd = STDIN_FILENO, out_fd = STDOUT_FILENO;
    char *in_file = NULL, *out_file = NULL;
    int append = 0;
    int argc = collect_argv(tl, argv, MAX_ARGS, &in_fd, &out_fd, &in_file, &out_file, &append);

    if (argc <= 0 || !argv[0])
    {
        *done = 1;
        return 0;
    }

    int first_cmd = 0;
    while (first_cmd < argc && is_assignment(argv[first_cmd]))
    {
        char *eq = strchr(argv[first_cmd], '=');
        if (eq && eq > argv[first_cmd])
        {
            size_t nlen = (size_t)(eq - argv[first_cmd]);
            char *name = malloc(nlen + 1);
            if (name)
            {
                for (size_t k = 0; k < nlen; k++)
                    name[k] = argv[first_cmd][k];
                name[nlen] = '\0';
                shell_setvar(sh, name, eq + 1);
                free(name);
            }
        }
        first_cmd++;
    }
    if (first_cmd >= argc)
    {
        sh->last_status = 0;
        *done = 0;
        return 0;
    }

    char *argv_expanded[MAX_ARGS];
    int ncmd = argc - first_cmd;
    for (int j = 0; j < ncmd; j++)
    {
        char *ex = expand_string(sh, argv[first_cmd + j]);
        argv_expanded[j] = ex ? ex : argv[first_cmd + j];
    }
    argv_expanded[ncmd] = NULL;

    if (pipe_stdin >= 0 && !in_file)
        in_fd = pipe_stdin;
    if (pipe_stdout >= 0 && !out_file)
        out_fd = pipe_stdout;

    if (in_file)
    {
        if (in_fd != STDIN_FILENO && in_fd != pipe_stdin)
            sys_close(in_fd);
        in_fd = sys_open(in_file, O_RDONLY, 0);
        if (in_fd < 0)
        {
            printf("%s: No such file or directory\n", in_file);
            sh->last_status = 1;
            *done = 1;
            return 1;
        }
    }
    if (out_file)
    {
        if (sh->restricted)
        {
            if (in_fd != STDIN_FILENO)
                sys_close(in_fd);
            printf("0x41sh: restricted: redirection to file disabled\n");
            sh->last_status = 1;
            *done = 1;
            return 1;
        }
        if (out_fd != STDOUT_FILENO && out_fd != pipe_stdout)
            sys_close(out_fd);
        int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
        out_fd = sys_open(out_file, flags, 0644);
        if (out_fd < 0)
        {
            if (in_fd != STDIN_FILENO)
                sys_close(in_fd);
            printf("%s: Permission denied\n", out_file);
            sh->last_status = 1;
            *done = 1;
            return 1;
        }
    }

    int saved_stdin = -1, saved_stdout = -1;
    if (in_fd != STDIN_FILENO)
    {
        saved_stdin = sys_dup(STDIN_FILENO);
        if (saved_stdin >= 0)
            sys_dup2(in_fd, STDIN_FILENO);
    }
    if (out_fd != STDOUT_FILENO)
    {
        saved_stdout = sys_dup(STDOUT_FILENO);
        if (saved_stdout >= 0)
            sys_dup2(out_fd, STDOUT_FILENO);
    }

    int ret = exec_cmd(sh, argv_expanded, in_fd, out_fd);

    for (int j = 0; j < ncmd; j++)
    {
        if (argv_expanded[j] != argv[first_cmd + j])
            free(argv_expanded[j]);
    }
    if (saved_stdin >= 0)
    {
        sys_dup2(saved_stdin, STDIN_FILENO);
        sys_close(saved_stdin);
    }
    if (saved_stdout >= 0)
    {
        sys_dup2(saved_stdout, STDOUT_FILENO);
        sys_close(saved_stdout);
    }
    if (in_fd != STDIN_FILENO)
        sys_close(in_fd);
    if (out_fd != STDOUT_FILENO)
        sys_close(out_fd);

    sh->last_status = ret < 0 ? 1 : ret;
    *done = 0;
    return ret;
}

static int run_pipeline(shell_t *sh, token_list_t *tl)
{
    int pipefd[2];
    int prev_read = STDIN_FILENO;
    int status = 0;

    for (;;)
    {
        token_t *t = token_peek(tl);
        if (!t || t->type == T_PIPE)
        {
            if (prev_read != STDIN_FILENO)
                sys_close(prev_read);
            return status;
        }
        if (t->type == T_EOF || t->type == T_SEMI || t->type == T_AND || t->type == T_OR)
        {
            if (prev_read != STDIN_FILENO)
                sys_close(prev_read);
            return status;
        }

        int next_is_pipe = 0;
        size_t start = tl->pos;
        while ((t = token_peek(tl)) != NULL
               && t->type != T_EOF && t->type != T_SEMI
               && t->type != T_AND && t->type != T_OR)
        {
            if (t->type == T_PIPE)
            {
                next_is_pipe = 1;
                break;
            }
            token_next(tl);
        }

        if (next_is_pipe)
        {
            token_next(tl);
            if (sys_pipe(pipefd) < 0)
            {
                if (prev_read != STDIN_FILENO)
                    sys_close(prev_read);
                return -1;
            }
            tl->pos = start;
            pid_t pid = sys_fork();
            if (pid < 0)
            {
                sys_close(pipefd[0]);
                sys_close(pipefd[1]);
                if (prev_read != STDIN_FILENO)
                    sys_close(prev_read);
                return -1;
            }
            if (pid == 0)
            {
                if (prev_read != STDIN_FILENO)
                    sys_dup2(prev_read, STDIN_FILENO);
                sys_dup2(pipefd[1], STDOUT_FILENO);
                sys_close(pipefd[0]);
                sys_close(pipefd[1]);
                if (prev_read != STDIN_FILENO)
                    sys_close(prev_read);
                int done;
                run_one(sh, tl, -1, -1, &done);
                sys_exit(sh->last_status);
            }
            if (prev_read != STDIN_FILENO)
                sys_close(prev_read);
            sys_close(pipefd[1]);
            prev_read = pipefd[0];
            tl->pos = start;
            while ((t = token_peek(tl)) != NULL
                   && t->type != T_PIPE && t->type != T_EOF
                   && t->type != T_SEMI && t->type != T_AND && t->type != T_OR)
                token_next(tl);
            if (token_peek(tl) && token_peek(tl)->type == T_PIPE)
                token_next(tl);
            continue;
        }

        tl->pos = start;
        int done;
        status = run_one(sh, tl, prev_read, -1, &done);
        if (prev_read != STDIN_FILENO)
            sys_close(prev_read);
        return status;
    }
}

int shell_run_cmd(shell_t *sh, const char *line)
{
    token_list_t tl;
    if (parse_line(sh, line, &tl) < 0)
        return -1;

    token_t *t;
    while ((t = token_peek(&tl)) != NULL && t->type != T_EOF)
    {
        if (t->type == T_SEMI)
        {
            token_next(&tl);
            continue;
        }
        if (t->type == T_AND)
        {
            token_next(&tl);
            if (sh->last_status != 0)
            {
                while ((t = token_peek(&tl)) != NULL
                       && t->type != T_EOF && t->type != T_SEMI)
                    token_next(&tl);
                continue;
            }
            continue;
        }
        if (t->type == T_OR)
        {
            token_next(&tl);
            if (sh->last_status == 0)
            {
                while ((t = token_peek(&tl)) != NULL
                       && t->type != T_EOF && t->type != T_SEMI)
                    token_next(&tl);
                continue;
            }
            continue;
        }
        sh->last_status = run_pipeline(sh, &tl);
    }
    token_list_free(&tl);
    return 0;
}

void shell_loop(shell_t *sh)
{
    char *line = NULL;
    size_t n = 0;
    for (;;)
    {
        if (sh->interactive)
            shell_print_prompt(sh);
        ssize_t len = getline(&line, &n, STDIN_FILENO);
        if (len < 0)
            break;
        if (len > 0 && line[len - 1] == '\n')
            line[--len] = '\0';
        if (len == 0)
            continue;
        shell_run_cmd(sh, line);
    }
    free(line);
}
