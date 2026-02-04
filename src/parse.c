#include "parse.h"
#include "string.h"
#include "malloc.h"
#include "stdio.h"

static void append_str(char **out, size_t *o, size_t *cap, const char *str)
{
    size_t len = strlen(str);
    while (*o + len + 1 > *cap)
    {
        *cap *= 2;
        char *nw = realloc(*out, *cap);
        if (!nw)
            return;
        *out = nw;
    }
    for (size_t i = 0; str[i]; i++)
        (*out)[(*o)++] = str[i];
}

static void append_status(shell_t *sh, char **out, size_t *o, size_t *cap)
{
    char st_buf[16];
    int st = sh->last_status, k = 0;
    int neg = (st < 0);
    if (neg)
        st = -st;
    do
    {
        st_buf[k++] = '0' + (st % 10);
        st /= 10;
    }
    while (st);
    if (neg)
        k++;
    while (*o + k + 1 > *cap)
    {
        *cap *= 2;
        char *nw = realloc(*out, *cap);
        if (!nw)
            return;
        *out = nw;
    }
    if (neg)
        (*out)[(*o)++] = '-';
    for (int j = (neg ? k - 2 : k - 1); j >= 0; j--)
        (*out)[(*o)++] = st_buf[j];
}

char *expand_string(shell_t *sh, const char *s)
{
    if (!s)
        return NULL;
    size_t n = strlen(s);
    size_t cap = n + 32;
    char *out = malloc(cap);
    if (!out)
        return NULL;
    size_t o = 0;
    for (size_t i = 0; i < n; )
    {
        if (s[i] == '$' && i + 1 < n)
        {
            if (s[i + 1] == '?')
            {
                append_status(sh, &out, &o, &cap);
                i += 2;
                continue;
            }
            if ((s[i + 1] >= 'a' && s[i + 1] <= 'z') || (s[i + 1] >= 'A' && s[i + 1] <= 'Z') || s[i + 1] == '_')
            {
                size_t start = i + 1;
                size_t end = start;
                while (end < n && ((s[end] >= 'a' && s[end] <= 'z') || (s[end] >= 'A' && s[end] <= 'Z')
                       || (s[end] >= '0' && s[end] <= '9') || s[end] == '_'))
                    end++;
                char *name = malloc(end - start + 1);
                if (name)
                {
                    for (size_t k = 0; k < end - start; k++)
                        name[k] = s[start + k];
                    name[end - start] = '\0';
                    const char *val = shell_getvar(sh, name);
                    if (!val)
                        val = shell_getenv(sh, name);
                    if (val)
                        append_str(&out, &o, &cap, val);
                    free(name);
                }
                i = end;
                continue;
            }
        }
        if (o + 1 >= cap)
        {
            cap *= 2;
            char *nw = realloc(out, cap);
            if (!nw)
            {
                free(out);
                return NULL;
            }
            out = nw;
        }
        out[o++] = s[i++];
    }
    out[o] = '\0';
    return out;
}

static int add_token(token_list_t *tl, token_type_t type, char *value, size_t len)
{
    if (tl->n >= tl->cap)
    {
        size_t new_cap = tl->cap ? tl->cap * 2 : 64;
        token_t *new_t = realloc(tl->tokens, new_cap * sizeof(token_t));
        if (!new_t)
            return -1;
        tl->tokens = new_t;
        tl->cap = new_cap;
    }
    tl->tokens[tl->n].type = type;
    tl->tokens[tl->n].value = value;
    tl->tokens[tl->n].len = len;
    tl->n++;
    return 0;
}

static const char *expand_var(shell_t *sh, const char *s, size_t *out_len, size_t *name_len)
{
    if (s[0] == '?')
    {
        *out_len = 0;
        *name_len = 0;
        return NULL;
    }
    const char *e = s;
    while ((*e >= 'a' && *e <= 'z') || (*e >= 'A' && *e <= 'Z')
           || (*e >= '0' && *e <= '9') || *e == '_')
        e++;
    if (e == s)
    {
        *out_len = 0;
        *name_len = 0;
        return NULL;
    }
    size_t nlen = (size_t)(e - s);
    char *name = malloc(nlen + 1);
    if (!name)
        return NULL;
    for (size_t i = 0; i < nlen; i++)
        name[i] = s[i];
    name[nlen] = '\0';
    const char *val = shell_getvar(sh, name);
    if (!val)
        val = shell_getenv(sh, name);
    free(name);
    *out_len = val ? strlen(val) : 0;
    *name_len = nlen;
    return val;
}

static int parse_word(shell_t *sh, const char *line, size_t *i, char *out, size_t out_max, size_t *out_len)
{
    size_t o = 0;
    while (line[*i])
    {
        char c = line[*i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '|' || c == ';'
            || c == '&' || c == '<' || c == '>')
            break;
        if (c == '\\')
        {
            (*i)++;
            if (line[*i])
            {
                if (o < out_max - 1)
                    out[o++] = line[*i];
                (*i)++;
            }
            continue;
        }
        if (c == '\'')
        {
            (*i)++;
            while (line[*i] && line[*i] != '\'')
            {
                if (o < out_max - 1)
                    out[o++] = line[*i];
                (*i)++;
            }
            if (line[*i])
                (*i)++;
            continue;
        }
        if (c == '"')
        {
            (*i)++;
            while (line[*i] && line[*i] != '"')
            {
                if (line[*i] == '\\')
                {
                    (*i)++;
                    if (line[*i])
                    {
                        if (o < out_max - 1)
                            out[o++] = line[*i];
                        (*i)++;
                    }
                    continue;
                }
                if (line[*i] == '$')
                {
                    if (o < out_max - 1)
                        out[o++] = '$';
                    (*i)++;
                    if (line[*i] == '?')
                    {
                        if (o < out_max - 1)
                            out[o++] = '?';
                        (*i)++;
                    }
                    else
                    {
                        while ((line[*i] >= 'a' && line[*i] <= 'z') || (line[*i] >= 'A' && line[*i] <= 'Z')
                               || (line[*i] >= '0' && line[*i] <= '9') || line[*i] == '_')
                        {
                            if (o < out_max - 1)
                                out[o++] = line[*i];
                            (*i)++;
                        }
                    }
                    continue;
                }
                if (o < out_max - 1)
                    out[o++] = line[*i];
                (*i)++;
            }
            if (line[*i])
                (*i)++;
            continue;
        }
        if (c == '$')
        {
            if (o < out_max - 1)
                out[o++] = '$';
            (*i)++;
            if (line[*i] == '?')
            {
                if (o < out_max - 1)
                    out[o++] = '?';
                (*i)++;
            }
            else
            {
                while ((line[*i] >= 'a' && line[*i] <= 'z') || (line[*i] >= 'A' && line[*i] <= 'Z')
                       || (line[*i] >= '0' && line[*i] <= '9') || line[*i] == '_')
                {
                    if (o < out_max - 1)
                        out[o++] = line[*i];
                    (*i)++;
                }
            }
            continue;
        }
        if (o < out_max - 1)
            out[o++] = c;
        (*i)++;
    }
    out[o] = '\0';
    *out_len = o;
    return 0;
}

int parse_line(shell_t *sh, const char *line, token_list_t *out)
{
    out->tokens = NULL;
    out->n = 0;
    out->cap = 0;
    out->pos = 0;
    size_t i = 0;
    char word[LINE_MAX];
    size_t wlen;

    while (line[i])
    {
        while (line[i] == ' ' || line[i] == '\t')
            i++;
        if (!line[i])
            break;

        if (line[i] == '|' && line[i + 1] == '|')
        {
            add_token(out, T_OR, NULL, 0);
            i += 2;
            continue;
        }
        if (line[i] == '|')
        {
            add_token(out, T_PIPE, NULL, 0);
            i++;
            continue;
        }
        if (line[i] == ';')
        {
            add_token(out, T_SEMI, NULL, 0);
            i++;
            continue;
        }
        if (line[i] == '&' && line[i + 1] == '&')
        {
            add_token(out, T_AND, NULL, 0);
            i += 2;
            continue;
        }
        if (line[i] == '<' && line[i + 1] == '<')
        {
            add_token(out, T_HEREDOC, NULL, 0);
            i += 2;
            continue;
        }
        if (line[i] == '<')
        {
            add_token(out, T_LREDIR, NULL, 0);
            i++;
            continue;
        }
        if (line[i] == '>' && line[i + 1] == '>')
        {
            add_token(out, T_APPEND, NULL, 0);
            i += 2;
            continue;
        }
        if (line[i] == '>')
        {
            add_token(out, T_RREDIR, NULL, 0);
            i++;
            continue;
        }

        parse_word(sh, line, &i, word, sizeof(word), &wlen);
        char *val = malloc(wlen + 1);
        if (!val)
        {
            token_list_free(out);
            return -1;
        }
        for (size_t k = 0; k <= wlen; k++)
            val[k] = word[k];
        add_token(out, T_WORD, val, wlen);
    }
    add_token(out, T_EOF, NULL, 0);
    return 0;
}

void token_list_free(token_list_t *tl)
{
    for (size_t i = 0; i < tl->n; i++)
    {
        if (tl->tokens[i].type == T_WORD && tl->tokens[i].value)
            free(tl->tokens[i].value);
    }
    free(tl->tokens);
    tl->tokens = NULL;
    tl->n = tl->cap = 0;
}

token_t *token_next(token_list_t *tl)
{
    if (tl->pos >= tl->n)
        return NULL;
    return &tl->tokens[tl->pos++];
}

token_t *token_peek(token_list_t *tl)
{
    if (tl->pos >= tl->n)
        return NULL;
    return &tl->tokens[tl->pos];
}
