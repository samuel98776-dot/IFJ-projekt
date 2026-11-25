// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: dstring.h
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include <stdbool.h>
#include <stddef.h>

/** @brief Dynamic string that grows as characters are appended */
typedef struct dstring {
  char *data;      /**< '\0'-terminated content, NULL after take or free */
  size_t length;   /**< number of characters without the '\0' */
  size_t capacity; /**< allocated bytes */
} dstring_t;

/**
 * @brief Initializes an empty string
 * @param ds string to initialize
 * @return true on success, false if allocation fails
 */
bool dstring_init(dstring_t *ds);

/**
 * @brief Appends one character, the buffer grows if needed
 * @param ds string to append to; it can be used again after take or free
 * @param c  character to append
 * @return true on success, false if allocation fails (ds stays unchanged)
 */
bool dstring_append(dstring_t *ds, char c);

/**
 * @brief Takes the content out of the string and leaves it empty
 * @param ds string to take from
 * @return the content; the caller frees it with free()
 */
char *dstring_take(dstring_t *ds);

/**
 * @brief Frees the content and leaves the string empty
 * @param ds string to free
 */
void dstring_free(dstring_t *ds);