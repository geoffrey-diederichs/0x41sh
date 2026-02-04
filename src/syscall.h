#ifndef SYSCALL_H
#define SYSCALL_H

#include "types.h"

ssize_t sys_read(int fd, void *buf, size_t count);
ssize_t sys_write(int fd, const void *buf, size_t count);
int sys_open(const char *pathname, int flags, mode_t mode);
int sys_close(int fd);
void *sys_brk(void *addr);
int sys_execve(const char *pathname, char *const argv[], char *const envp[]);
void sys_exit(int status) __attribute__((noreturn));
pid_t sys_fork(void);
pid_t sys_wait4(pid_t pid, int *wstatus, int options, void *rusage);
int sys_pipe(int pipefd[2]);
int sys_dup(int oldfd);
int sys_dup2(int oldfd, int newfd);
long sys_getcwd(char *buf, size_t size);
int sys_chdir(const char *path);
uid_t sys_getuid(void);
uid_t sys_geteuid(void);
int sys_setuid(uid_t uid);
int sys_setgid(gid_t gid);
int sys_setreuid(uid_t ruid, uid_t euid);
int sys_setregid(gid_t rgid, gid_t egid);
pid_t sys_getpid(void);
int sys_uname(void *buf);

#endif
