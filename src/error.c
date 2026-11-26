// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: error.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "error.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Function that frees the memory of the compiler before it exits. */
static void (*cleanup_fn)(void) = NULL;

void error_register_cleanup(void (*fn)(void)) { cleanup_fn = fn; }

/* stdout is only for the generated code. cleanup_fn is cleared before the
 * call, so an error inside it cannot call it again. */
_Noreturn void error_exit(error_code_t code, int line, const char *fmt, ...) {

  fflush(stdout);

  fprintf(stderr, "ERROR: %d", (int)code);
  if (line > 0) {
    fprintf(stderr, " on line %d", (int)line);
  }
  if (fmt != NULL) {
    fputs(": ", stderr);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputs("\n", stderr);
  }
  if (cleanup_fn != NULL) {
    void (*fn)(void) = cleanup_fn;
    cleanup_fn = NULL;
    fn();
  }

  exit((int)code);
}

/* malloc(0) may return NULL without an error, so size 0 asks for 1 byte. */
void *error_malloc(size_t size) {
  void *ptr = malloc(size == 0 ? 1 : size);

  if (ptr == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "Failed to allocate %zu bytes",
               size);
  }
  return ptr;
}

/* +1 for the terminating '\0', which memcpy copies too. */
char *error_strdup(const char *src) {

  size_t length = strlen(src) + 1;
  char *copy = error_malloc(length);
  memcpy(copy, src, length);
  return copy;
}

/* realloc(NULL, size) works like malloc. */
void *error_realloc(void *ptr, size_t size) {

  void *new_ptr = realloc(ptr, size == 0 ? 1 : size);
  if (new_ptr == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "Failed to allocate %zu bytes",
               size);
  }
  return new_ptr;
}