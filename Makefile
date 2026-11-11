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
TEST_SRC = tests/test_expression.c tests/scanner_stub.c \
		   src/expression.c src/ast.c src/stack.c src/error.c 
TEST_TARGET = test_expression

TEST_ERR_SRC = tests/test_expression_errors.c tests/scanner_stub.c \
				src/expression.c src/ast.c src/stack.c src/error.c
TEST_ERR_TARGET = test_expression_errors

TEST_SYM_SRC = tests/test_symtable.c src/symtable.c src/hashtable.c src/error.c
TEST_SYM_TARGET = test_symtable

build: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

clean:
	rm -f src/*.o src/*.d $(TARGET) $(TEST_TARGET) $(TEST_ERR_TARGET) $(TEST_SYM_TARGET)

test: $(TEST_SRC)
	$(CC) -std=c11 -Wall -Wextra -g -Isrc $(TEST_SRC) -o $(TEST_TARGET)
	./$(TEST_TARGET)

test_errors: $(TEST_ERR_SRC)
	$(CC) -std=c11 -Wall -Wextra -g -Isrc $(TEST_ERR_SRC) -o $(TEST_ERR_TARGET)
	./$(TEST_ERR_TARGET)

test_symtable: $(TEST_SYM_SRC)
	$(CC) -std=c11 -Wall -Wextra -g -Isrc $(TEST_SYM_SRC) -o $(TEST_SYM_TARGET)
	./$(TEST_SYM_TARGET)

check:
	clang-format --dry-run --Werror $(SRC) $(HDR)
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 --quiet src/

format:
	clang-format -i $(SRC) $(HDR)

build-check: check build

.PHONY: build clean check format build-check test test_errors test_symtable

-include $(DEP)