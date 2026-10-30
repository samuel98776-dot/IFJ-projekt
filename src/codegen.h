// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.h
//
// Authors:
//	Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#include <stdbool.h>

void emit_int(long long value); // TODO:make static in codegen.c and remove from
                                // header(now only for testing)
void emit_bool(bool value);
void emit_nil(void);
void emit_string(const char *str);