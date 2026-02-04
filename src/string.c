#include "string.h"

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p)
        p++;
    return (size_t)(p - s);
}

char *strcpy(char *dest, const char *src)
{
    char *d = dest;
    while ((*d++ = *src++))
        ;
    return dest;
}

char *strchr(const char *s, int c)
{
    for (; *s; s++)
    {
        if ((unsigned char)*s == (unsigned char)c)
            return (char *)s;
    }
    return (c == 0) ? (char *)s : NULL;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s2 && *s1 == *s2)
    {
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    if (n == 0)
        return 0;
    while (n-- && *s1 && *s2 && *s1 == *s2)
    {
        s1++;
        s2++;
    }
    return n == (size_t)-1 ? 0 : (unsigned char)*s1 - (unsigned char)*s2;
}

int atoi(const char *s)
{
    int n = 0;
    while (*s >= '0' && *s <= '9')
        n = n * 10 + (*s++ - '0');
    return n;
}
