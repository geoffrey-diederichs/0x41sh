#include "stdio.h"
#include "string.h"
#include "syscall.h"
#include "malloc.h"

#define STDIN_FD  0
#define STDOUT_FD 1

int putchar(int c)
{
    unsigned char ch = (unsigned char)c;
    ssize_t n = sys_write(STDOUT_FD, &ch, 1);
    return (n == 1) ? c : -1;
}

int puts(const char *s)
{
    if (!s)
        return -1;
    size_t len = strlen(s);
    ssize_t n = sys_write(STDOUT_FD, s, len);
    if (n != (ssize_t)len)
        return -1;
    return putchar('\n') == '\n' ? 0 : -1;
}

static void putnbr_rec(int n)
{
    if (n < 0)
    {
        putchar('-');
        if (n == -2147483647 - 1)
        {
            putchar('2');
            n = 147483648;
        }
        else
        {
            n = -n;
        }
    }
    if (n >= 10)
        putnbr_rec(n / 10);
    putchar('0' + (n % 10));
}

int putnbr(int n)
{
    putnbr_rec(n);
    return 0;
}

static void puthex(unsigned long x)
{
    const char hex[] = "0123456789abcdef";
    if (x == 0)
    {
        putchar('0');
        return;
    }
    char buf[20];
    int n = 0;
    while (x)
    {
        buf[n++] = hex[x & 0xf];
        x >>= 4;
    }
    while (n--)
        putchar(buf[n]);
}

int printf(const char *format, ...)
{
    __builtin_va_list ap;
    __builtin_va_start(ap, format);
    int count = 0;
    for (; *format; format++)
    {
        if (*format != '%')
        {
            putchar(*format);
            count++;
            continue;
        }
        format++;
        if (*format == 's')
        {
            const char *s = __builtin_va_arg(ap, const char *);
            if (!s)
                s = "(null)";
            for (; *s; s++)
            {
                putchar(*s);
                count++;
            }
        }
        else if (*format == 'd')
        {
            int n = __builtin_va_arg(ap, int);
            putnbr(n);
            count++;
        }
        else if (*format == 'c')
        {
            int c = __builtin_va_arg(ap, int);
            putchar(c);
            count++;
        }
        else if (*format == '%')
        {
            putchar('%');
            count++;
        }
        else if (*format == 'p')
        {
            unsigned long p = (unsigned long)__builtin_va_arg(ap, void *);
            putchar('0');
            putchar('x');
            puthex(p);
            count += 2;
        }
    }
    __builtin_va_end(ap);
    return count;
}

#define GETLINE_INIT 128

ssize_t getline(char **lineptr, size_t *n, int fd)
{
    if (!lineptr || !n || fd < 0)
        return -1;
    if (!*lineptr || *n == 0)
    {
        *n = GETLINE_INIT;
        *lineptr = malloc(GETLINE_INIT);
        if (!*lineptr)
            return -1;
    }
    size_t cap = *n;
    char *buf = *lineptr;
    size_t len = 0;
    for (;;)
    {
        if (len + 1 >= cap)
        {
            cap = cap ? cap * 2 : GETLINE_INIT;
            char *newbuf = realloc(buf, cap);
            if (!newbuf)
                return -1;
            buf = newbuf;
            *lineptr = buf;
            *n = cap;
        }
        ssize_t r = sys_read(fd, buf + len, 1);
        if (r <= 0)
        {
            if (len == 0)
                return -1;
            buf[len] = '\0';
            return (ssize_t)len;
        }
        if (buf[len] == '\n')
        {
            len++;
            buf[len] = '\0';
            return (ssize_t)len;
        }
        len++;
    }
}
