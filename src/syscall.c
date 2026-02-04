#include "syscall.h"

static inline long do_syscall1(long n, long a1)
{
    long ret;
    asm volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return ret;
}

static inline long do_syscall2(long n, long a1, long a2)
{
    long ret;
    asm volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return ret;
}

static inline long do_syscall3(long n, long a1, long a2, long a3)
{
    long ret;
    asm volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return ret;
}

static inline long do_syscall4(long n, long a1, long a2, long a3, long a4)
{
    long ret;
    register long r10 asm("r10") = a4;
    asm volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10) : "rcx", "r11", "memory");
    return ret;
}

static inline long do_syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6)
{
    long ret;
    register long r10 asm("r10") = a4;
    register long r8 asm("r8") = a5;
    register long r9 asm("r9") = a6;
    asm volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return ret;
}

ssize_t sys_read(int fd, void *buf, size_t count)
{
    return (ssize_t)do_syscall3(SYS_read, fd, (long)buf, count);
}

ssize_t sys_write(int fd, const void *buf, size_t count)
{
    return (ssize_t)do_syscall3(SYS_write, fd, (long)buf, count);
}

int sys_open(const char *pathname, int flags, mode_t mode)
{
    return (int)do_syscall3(SYS_open, (long)pathname, flags, mode);
}

int sys_close(int fd)
{
    return (int)do_syscall1(SYS_close, fd);
}

void *sys_brk(void *addr)
{
    return (void *)do_syscall1(SYS_brk, (long)addr);
}

int sys_execve(const char *pathname, char *const argv[], char *const envp[])
{
    return (int)do_syscall3(SYS_execve, (long)pathname, (long)argv, (long)envp);
}

void sys_exit(int status)
{
    do_syscall1(SYS_exit, status);
    for (;;) {}
}

pid_t sys_fork(void)
{
    return (pid_t)do_syscall1(SYS_fork, 0);
}

pid_t sys_wait4(pid_t pid, int *wstatus, int options, void *rusage)
{
    return (pid_t)do_syscall4(SYS_wait4, pid, (long)wstatus, options, (long)rusage);
}

int sys_pipe(int pipefd[2])
{
    return (int)do_syscall1(SYS_pipe, (long)pipefd);
}

int sys_dup(int oldfd)
{
    return (int)do_syscall1(SYS_dup, oldfd);
}

int sys_dup2(int oldfd, int newfd)
{
    return (int)do_syscall2(SYS_dup2, oldfd, newfd);
}

long sys_getcwd(char *buf, size_t size)
{
    return do_syscall2(SYS_getcwd, (long)buf, size);
}

int sys_chdir(const char *path)
{
    return (int)do_syscall1(SYS_chdir, (long)path);
}

uid_t sys_getuid(void)
{
    return (uid_t)do_syscall1(SYS_getuid, 0);
}

uid_t sys_geteuid(void)
{
    return (uid_t)do_syscall1(SYS_geteuid, 0);
}

int sys_setuid(uid_t uid)
{
    return (int)do_syscall1(SYS_setuid, uid);
}

int sys_setgid(gid_t gid)
{
    return (int)do_syscall1(SYS_setgid, gid);
}

int sys_setreuid(uid_t ruid, uid_t euid)
{
    return (int)do_syscall2(SYS_setreuid, ruid, euid);
}

int sys_setregid(gid_t rgid, gid_t egid)
{
    return (int)do_syscall2(SYS_setregid, rgid, egid);
}

pid_t sys_getpid(void)
{
    return (pid_t)do_syscall1(SYS_getpid, 0);
}

int sys_uname(void *buf)
{
    return (int)do_syscall1(SYS_uname, (long)buf);
}
