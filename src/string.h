#ifndef STRING_H
#define STRING_H

#include "types.h"

size_t strlen(const char *s);
char *strcpy(char *dest, const char *src);
char *strchr(const char *s, int c);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
int atoi(const char *s);

#endif
