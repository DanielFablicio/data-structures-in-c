CC := gcc
CFLAGS := -Wall -Wextra -Werror -pedantic -g
SANITIZER := -fsanitize=address -fno-common

BIN_DIR := bin
OBJ_DIR := obj

SRCS := tests/framework/unity.c $(wildcard tests/*.c) $(wildcard adts/*.c)
OBJS := $(SRCS:%.c=$(OBJ_DIR)/%.o)
EXEC := $(BIN_DIR)/test

all: test

test: $(EXEC)
	./$(BIN_DIR)/$@

$(EXEC): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(SANITIZER) $^ -o $@

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SANITIZER) -c $< -o $@

.PHONY: print clean
print:
	@echo "Sources: $(SRCS)"
	@echo "Objects: $(OBJS)"
	@echo "Executable: $(EXEC)"

clean:
	rm -r $(BIN_DIR) $(OBJ_DIR)
