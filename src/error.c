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

// funkcia kt. pred ukoncenim uvolni pamat prekladaca
// static -> viditelna len v tomto subore
static void (*cleanup_fn)(void) = NULL;

void error_register_cleanup(void (*fn)(void)) { cleanup_fn = fn; }

// hlasky idu na stderr, na stdout patri len medzikod
// riadok sa vypisuje len ak je nenulovy
//"...." argumenty nemaju mena -> vypisuju pomocou vfprintf cez va_list
// celanup_fn vynulujeme aby sa nezacyklila v pripade ze skonci chybou

_Noreturn void error_exit(error_code_t code, size_t line, const char *fmt,
                          ...) {

  fflush(stdout);

  fprintf(stderr, "ERROR: %d", (int)code);
  if (line > 0) {
    fprintf(stderr, " on line %d", (int)line);
  }

  fputs(": ", stderr);
  va_list args;
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);
  fputs("\n", stderr);

  if (cleanup_fn != NULL) {
    void (*fn)(void) = cleanup_fn;
    cleanup_fn = NULL;
    fn();
  }

  exit((int)code);
}

// malloc(0) moze vratit NULL aj bez ERRORU, preto vyziadame pri size 0 jeden
// bajt -> NULL je vzdy zlyhanie

void *error_malloc(size_t size) {

  void *ptr = malloc(size == 0 ? 1 : size);
  if (ptr == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nepodarilo sa alokovat %zu B",
               size);
  }
  return ptr;
}

// allokujeme o bajt naviac kvoli '\0'
// memcpy o retazci nevie nic -> preto mu predame celu dlzku aj s '\0'

char *error_strdup(const char *src) {

  size_t length = strlen(src) + 1;
  char *copy = error_malloc(length);
  memcpy(copy, src, length);
  return copy;
}

// ak je ptr NULL, realloc sa chova ako malloc -> volajuci moze hned zvacsovat
// aj s prazdnym bufferom pri zlyhani je povodny blok platny, ale preklad sa aj
// tak ukonci

void *error_realloc(void *ptr, size_t size) {

  void *new_ptr = realloc(ptr, size == 0 ? 1 : size);
  if (new_ptr == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nepodarilo sa alokovat %zu B",
               size);
  }
  return new_ptr;
}