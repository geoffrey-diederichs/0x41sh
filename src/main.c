#include "shell.h"
#include "string.h"
#include "stdio.h"
#include "syscall.h"
#include "malloc.h"

static int get_uid_gid(const char *username, uid_t *uid, gid_t *gid, char *home_buf, size_t home_size)
{
    int fd = sys_open("/etc/passwd", O_RDONLY, 0);
    if (fd < 0)
        return -1;

    char *line = NULL;
    size_t n = 0;
    int found = 0;

    while (getline(&line, &n, fd) > 0)
    {
        char *p = line;
        char *name_end = strchr(p, ':');
        if (!name_end)
            continue;
        if ((size_t)(name_end - p) != strlen(username)
            || strncmp(p, username, name_end - p) != 0)
            continue;

        p = name_end + 1;
        char *uid_end = strchr(p, ':');
        if (!uid_end)
            continue;
        p = uid_end + 1;
        uid_end = strchr(p, ':');
        if (!uid_end)
            continue;
        *uid = (uid_t)atoi(p);

        p = uid_end + 1;
        char *gid_end = strchr(p, ':');
        if (!gid_end)
            continue;
        *gid = (gid_t)atoi(p);

        p = gid_end + 1;
        char *gecos_end = strchr(p, ':');
        if (!gecos_end)
            continue;
        p = gecos_end + 1;
        char *home_end = strchr(p, ':');
        if (!home_end)
            continue;

        if (home_buf && home_size > 0)
        {
            size_t len = (size_t)(home_end - p);
            if (len >= home_size)
                len = home_size - 1;
            for (size_t i = 0; i < len; i++)
                home_buf[i] = p[i];
            home_buf[len] = '\0';
        }
        found = 1;
        break;
    }
    free(line);
    sys_close(fd);
    return found ? 0 : -1;
}

__attribute__((noinline))
static int do_user_switch(shell_t *sh, const char *username, char *home_buf, size_t home_size)
{
    char user_buf[64];
    strcpy(user_buf, username);

    uid_t uid;
    gid_t gid;
    home_buf[0] = '\0';
    if (get_uid_gid(user_buf, &uid, &gid, home_buf, home_size) != 0)
    {
        const char *msg = "0x41sh: user not found\n";
        for (const char *s = msg; *s; s++)
            (void)sys_write(STDERR_FILENO, s, 1);
        return -1;
    }
    if (sys_setregid(gid, gid) < 0 || sys_setreuid(uid, uid) < 0)
    {
        const char *msg = "0x41sh: cannot change user (need privileges)\n";
        for (const char *s = msg; *s; s++)
            (void)sys_write(STDERR_FILENO, s, 1);
        return -1;
    }
    shell_setvar(sh, "USER", user_buf);
    shell_setvar(sh, "LOGNAME", user_buf);
    if (home_buf[0])
        shell_setvar(sh, "HOME", home_buf);
    return 0;
}

int main(int argc, char **argv, char **envp)
{
    shell_t sh;
    char *cmd_line = NULL;
    int i;

    shell_init(&sh, envp);
    sh.interactive = 1;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--command") == 0)
        {
            if (i + 1 < argc)
            {
                cmd_line = argv[i + 1];
                i++;
            }
            sh.interactive = 0;
            continue;
        }
        if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--restricted") == 0)
        {
            sh.restricted = 1;
            continue;
        }
        if (strcmp(argv[i], "-u") == 0 || strcmp(argv[i], "--user") == 0)
        {
            if (i + 1 < argc)
            {
                sh.user_switch = argv[i + 1];
                i++;
            }
            continue;
        }
    }

    if (sh.user_switch)
    {
        char home_buf[512];
        if (do_user_switch(&sh, sh.user_switch, home_buf, sizeof(home_buf)) != 0)
            sys_exit(1);
    }

    if (cmd_line)
    {
        shell_run_cmd(&sh, cmd_line);
        sys_exit(sh.last_status);
    }

    shell_loop(&sh);
    sys_exit(sh.last_status);
}
