#ifndef TYPES_H
#define TYPES_H

typedef unsigned long size_t;
typedef long ssize_t;
typedef int pid_t;
typedef unsigned int uid_t;
typedef unsigned int gid_t;
typedef long off_t;
typedef int mode_t;

#define NULL ((void *)0)

#define SYS_read         0
#define SYS_write        1
#define SYS_open         2
#define SYS_close        3
#define SYS_brk          12
#define SYS_execve       59
#define SYS_exit         60
#define SYS_getpid       39
#define SYS_fork         57
#define SYS_wait4        61
#define SYS_pipe         22
#define SYS_dup          32
#define SYS_dup2         33
#define SYS_getcwd       79
#define SYS_chdir        80
#define SYS_getuid       102
#define SYS_geteuid      107
#define SYS_setuid       105
#define SYS_setgid       106
#define SYS_setreuid     113
#define SYS_setregid     114
#define SYS_getpid        39
#define SYS_uname         63

#define O_RDONLY   0
#define O_WRONLY   1
#define O_RDWR     2
#define O_CREAT    64
#define O_APPEND   1024
#define O_TRUNC    512

#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

#endif
