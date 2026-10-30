// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.h
//
// Authors:
//	Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#include "codegen.h"
#include <stdio.h>

// 1. Constants
void emit_int(long long value) { // long long - spec.section 7.3 : "int in
                                 // ifjcode26 repreents 64bit number"
  printf("int@%lld", value);
}
void emit_bool(bool value) { printf("bool@%s", value ? "true" : "false"); }

void emit_nil(void) { printf("nil@nil"); }

// char. 0-32 , '#' '\' must be written as \xyz , 3-digit desimal ASCII code,
// IFJcode26 spec.section 7.3
void emit_string(const char *str) {
  printf("string@");
  for (size_t i = 0; str[i] != '\0'; i++) {
    unsigned char c = (unsigned char)str[i];
    if (c <= 32 || c == 35 || c == 92) {
      printf("\\%03d", c);
    } else {
      putchar(c);
    }
  }
}

/*
2. Labels


*/

/*
3. Program prologue and epilogue

*/

/*
4. Build-in funcs

*/

/*
5. Expressions

*/

/*
6. Statements

*/

/*
7. Functions

*/

/*
8. Public interface

*/