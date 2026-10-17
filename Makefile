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

build: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

clean:
	rm -f $(OBJ) $(TARGET) $(DEP)

check:
	clang-format --dry-run --Werror $(SRC) $(HDR)
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 --quiet src/

format:
	clang-format -i $(SRC) $(HDR)

build-check: check build

.PHONY: build clean check format build-check

-include $(DEP)