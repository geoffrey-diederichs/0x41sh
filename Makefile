NAME    = 0x41sh
SRCDIR  = src
OBJDIR  = obj
CC      = gcc
AS      = nasm
CFLAGS  = -Wall -Wextra -I$(SRCDIR) -nostdlib -ffreestanding -fno-stack-protector -fno-pie -fno-builtin -O2
ASFLAGS = -f elf64
LDFLAGS = -nostdlib -static -no-pie

SRCS_C  = $(wildcard $(SRCDIR)/*.c)
SRCS_ASM = $(SRCDIR)/crt0.asm
OBJS_C  = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SRCS_C))
OBJS_ASM = $(patsubst $(SRCDIR)/%.asm,$(OBJDIR)/%.o,$(SRCS_ASM))
OBJS    = $(OBJS_C) $(OBJS_ASM)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: $(SRCDIR)/%.asm | $(OBJDIR)
	$(AS) $(ASFLAGS) -o $@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
