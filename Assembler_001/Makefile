CC      = cc
CFLAGS  = -Wall -Wextra -g -std=gnu11 -MMD -MP
SRCS    = main.c base_parser.c line.c token.c util.c lex.yy.c \
          symbol_table.c instruction_table.c pass1.c pass2.c errors.c
OBJS    = $(SRCS:.c=.o)
DEPS    = $(OBJS:.o=.d)
TARGET  = assembler

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

# flex makes lex.yy.c from asm.l
lex.yy.c: asm.l token.h
	flex asm.l

run: $(TARGET)
	./$(TARGET) test_errors.asm

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET) lex.yy.c

# pulls in the generated .d files; the - means "fine if absent"
-include $(DEPS)

.PHONY: all run clean