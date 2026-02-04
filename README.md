# 0x41sh — Rendu

Shell UNIX minimal (style tcsh), compilé **sans libc** (nolibc).

- **Binaire** : `0x41sh`, statiquement lié, non strippé
- **Arguments** : `-c` / `--command <cmd>`, `-r` / `--restricted`, `-u` / `--user <user>`
- **Builtins** : cd, echo, exit, env, set, setenv, unsetenv, alias, unalias, true, false, history, type
- **Prompt** : `[user@hostname] répertoire_courant >`
- **Redirections** : `>`, `<`, `>>`, `<<`
- **Pipelines** : `cmd1 | cmd2`
- **Séparateurs** : `;`, `&&`, `||`
- **Variables** : `name=value`, `$?`, set, setenv, unsetenv
- **Guillemets** : simples `'...'`, doubles `"..."`, backslash `\`

---

## Structure du code

| Fichier | Rôle |
|--------|------|
| `src/crt0.asm` | Point d’entrée (argc, argv, envp → main) |
| `src/main.c` | Parsing des options, shell_init, shell_loop / -c |
| `src/shell.c` | Boucle principale, prompt, pipelines, redirections, variables |
| `src/parse.c` | Parser (tokens, guillemets, variables) |
| `src/builtin.c` | Implémentation des builtins |
| `src/exec.c` | Recherche dans PATH, fork/execve |
| `src/syscall.c` | Wrappers syscall (read, write, fork, execve, pipe, dup2, etc.) |
| `src/string.c` | strlen, strcpy, strcmp, strchr, strncmp |
| `src/stdio.c` | putchar, puts, printf, getline |
| `src/malloc.c` | malloc, free, realloc |
| `src/types.h` | Types et numéros de syscall x86_64 |

---

## Comment utiliser le projet

### Compilation

```bash
make          # produit 0x41sh
make clean    # supprime les .o
make fclean   # supprime .o et l’exécutable
make re       # fclean + make
```

### Utilisation

**Mode interactif** :
```bash
./0x41sh
```

**Une commande puis quitter** (`-c` / `--command`) :
```bash
./0x41sh -c "echo hello"
./0x41sh --command "echo hello world"
```

**Plusieurs commandes** (`;`, `&&`, `||`) :
```bash
./0x41sh -c "echo a; echo b"
./0x41sh -c "true && echo ok"
./0x41sh -c "false || echo fallback"
```

**Redirections** :
```bash
./0x41sh -c "echo contenu > /tmp/fichier"
./0x41sh -c "cat < /tmp/fichier"
./0x41sh -c "echo ligne2 >> /tmp/fichier"
```

**Pipelines** :
```bash
./0x41sh -c "echo hello | cat"
./0x41sh -c "echo foo | cat | cat"
```

**Variables et builtins** :
```bash
./0x41sh -c "A=v; set"
./0x41sh -c "false; echo \$?"
./0x41sh -c "setenv X 1; env"
./0x41sh -c "cd /tmp; echo done"
./0x41sh -c "type cat"
```

**Guillemets** :
```bash
./0x41sh -c "echo 'a b'"
./0x41sh -c 'echo "$?"'
```

**Mode restreint** :
```bash
./0x41sh -r -c "cd \$HOME" 
```

**Changement d'utilisateur** :
```bash
./0x41sh -u nobody -c "id"
```

---

## Mode restreint

- Il est interdit de quitter **`HOME`**
- Toute redirection **vers un fichier** (`>` ou `>>`) est interdite
- Toute commande dont le **premier argument** contient un `/` est refusée

```bash
./0x41sh -r -c "cd \$HOME"           # ok
./0x41sh -r -c "cd \$HOME/Docs"      # ok si Docs existe sous \$HOME
./0x41sh -r -c "cd /tmp"             # refusé : cd: restricted: cannot leave ...
./0x41sh -r -c "echo x > f"          # refusé : redirection to file disabled
./0x41sh -r -c "echo x >> f"         # refusé : redirection to file disabled
./0x41sh -r -c "cat < f"             # ok (redirection d’entrée autorisée)
./0x41sh -r -c "echo a | cat"        # ok (pipe autorisé)
./0x41sh -r -c "/bin/ls"             # refusé : /bin/ls: restricted: path with / disabled
./0x41sh -r -c "ls"                  # ok (recherche dans PATH)
```

---

## Vulnérabilités

### Commandes pour exécuter les vulnérabilités

```bash
# 1. Bypass mode restreint (chemin relatif)
./0x41sh -r -c "./0x41sh -c id"

# 2. Stack buffer overflow (-u)
./0x41sh -u $(python3 -c 'print("A"*120)')

# 3. Format string (echo → printf)
./0x41sh -c 'echo %p%p%p%p'

# 4. Stack buffer overflow (setenv)
PAYLOAD=$(python3 -c "print('A'*120)")
./0x41sh -c "setenv X $PAYLOAD"

# 5. Heap overflow (setenv nom/valeur très longs ; 100000 reste sous ARG_MAX)
NAME=$(python3 -c "print('A'*100)")
VAL=$(python3 -c "print('B'*100000)")
./0x41sh -c "setenv $NAME $VAL"
```

---

### Logique bug

`src/exec.c`

```c
if (sh->restricted && argv[0][0] == '/')
```

En mode `-r`, lancer `./0x41sh -r -c "./bin/sh"` ou placer un binaire dans un sous-répertoire et l’exécuter par un chemin relatif contourne l’interdiction.

```bash
./0x41sh -r -c "../../../../../../../../bin/sh"
```

### Stack buffer overflow

`src/main.c`

```c
char user_buf[64];
strcpy(user_buf, username);
```

Un argument `-u` de plus de 64 bytes overflow.

```bash
./0x41sh -u $(python3 -c 'print("A"*120)')
```

### Format string

`src/builtin.c`

```c
printf(argv[i]);
```

Les arguments de `echo` sont directement envoyé à `printf`.

```bash
./0x41sh -c 'echo %p %p %p %p'
```

### Stack buffer overflow (setenv)

`src/builtin.c`

```c
static int do_setenv_val(shell_t *sh, const char *name, const char *val)
{
    char val_buf[64];
    strcpy(val_buf, val);
    return shell_setenv(sh, name, val_buf);
}
```

Une valeur longue passée à `setenv` overflow `val_buf`.

```bash
PAYLOAD=$(python3 -c "print('A'*120)")
./0x41sh -c "setenv X $PAYLOAD"
```

### Interger overflow et heap overflow

`src/exec.c`

```c
size_t entry_size = nlen + 1 + vlen + 1;
char *entry = malloc(entry_size);
// ...
strcpy(entry, sh->vars[i]);
strcpy(entry + nlen + 1, sh->vars[i + 1]);
```

Si les variables envoyés à `setenv` sont trop grandes, elles provoquent un interger overflow et un heap overflow.

```bash
NAME=$(python3 -c "print('A'*100)")
VAL=$(python3 -c "print('B'*100000)")
./0x41sh -c "setenv $NAME $VAL"
```