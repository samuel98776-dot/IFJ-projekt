// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: hashtable.h
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stddef.h>

/** @brief Results of hashtable_insert */
typedef enum {
  HT_INSERTED,           /**< key was added */
  HT_KEY_ALREADY_EXISTS, /**< key is already in the table, nothing changed */
  HT_ALLOCATION_FAILURE  /**< no free slot found (table is full) */
} HT_Insert_Return_Values;

/** Hash table with string keys and void * values (open addressing). */
typedef struct Hashtable Htable;

/**
 * @brief Creates an empty table, ends with code 99 if allocation fails
 * @return new table, never NULL
 */
Htable *hashtable_create(void);

/**
 * @brief Frees the table and all its keys
 * @param t          table to free, NULL does nothing
 * @param free_value function that frees one value, or NULL to keep the values
 */
void hashtable_destroy(Htable *t, void (*free_value)(void *));

/**
 * @brief Inserts a key with its value, the key is copied
 * @param t     table
 * @param key   key to insert
 * @param value value stored under the key; the table does not copy it
 * @return HT_INSERTED, or why the key was not inserted
 */
HT_Insert_Return_Values hashtable_insert(Htable *t, const char *key,
                                         void *value);

/**
 * @brief Finds the value stored under a key
 * @param t   table
 * @param key key to find
 * @return value of the key, or NULL if the key is not in the table
 */
void *hashtable_search(const Htable *t, const char *key);

/**
 * @brief Returns the number of keys in the table
 * @param t table, must not be NULL
 * @return number of inserted keys
 */
size_t hashtable_count(const Htable *t);

#endif // HASHTABLE_H
