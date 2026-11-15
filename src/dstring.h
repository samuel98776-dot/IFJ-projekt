// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: dstring.h
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include <stdbool.h>
#include <stddef.h>

typedef struct dstring{
    char *data;
    size_t length;
    size_t capacity;
}dstring_t;

bool dstring_init(dstring_t *ds);
bool dstring_append(dstring_t *ds, char c);
char * dstring_take(dstring_t *ds);
void dstring_free(dstring_t *ds);