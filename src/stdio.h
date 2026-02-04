#ifndef STDIO_H
#define STDIO_H

#include "types.h"

int putchar(int c);
int puts(const char *s);
int putnbr(int n);
int printf(const char *format, ...);
ssize_t getline(char **lineptr, size_t *n, int fd);

#endif
