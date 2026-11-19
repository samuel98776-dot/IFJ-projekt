// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: hashtable.h
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stddef.h>

typedef enum {
  HT_INSERTED,
  HT_KEY_ALREADY_EXISTS,
  HT_ALLOCATION_FAILURE
} HT_Insert_Return_Values;

typedef struct Hashtable Htable;

Htable *hashtable_create(void);

void hashtable_destroy(Htable *t, void (*free_value)(void *));
HT_Insert_Return_Values hashtable_insert(Htable *t, const char *key,
                                         void *value);

void *hashtable_search(const Htable *t, const char *key);
size_t hashtable_count(const Htable *t);
#endif