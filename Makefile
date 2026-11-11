# Project: Implementation of a compiler for the imperative language IFJ26
#
# File: Makefile
#
# Authors:
#	Matej Nunhardt (xnunham00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g -MMD -MP
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
DEP = $(OBJ:.o=.d)
HDR = $(wildcard src/*.h)

TARGET = ifj26

TEST_SYM_SRC = tests/test_symtable.c src/symtable.c src/hashtable.c src/error.c
TEST_SYM_TARGET = test_symtable
build: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET) 

clean:
	rm -f src/*.o src/*.d $(OBJ) $(TARGET) $(DEP) $(TEST_SYM_TARGET)

test_symtable: $(TEST_SYM_SRC)
	$(CC) -std=c11 -Wall -Wextra -g -Isrc $(TEST_SYM_SRC) -o $(TEST_SYM_TARGET)
	./$(TEST_SYM_TARGET)

check:
	clang-format --dry-run --Werror $(SRC) $(HDR)
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 --quiet src/

format:
	clang-format -i $(SRC) $(HDR)

build-check: check build

.PHONY: build clean check format build-check test_symtable

-include $(DEP)