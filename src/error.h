// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: error.h
//
// Authors:
//	Anton Kučík (xkucika00)

#ifndef ERROR_H
#define ERROR_H

#include <stddef.h>

/** @brief Return codes of the compiler (spec. section 6), 8 and 9 do not exist
 */
typedef enum {
  ERR_NONE = 0,             /**< compilation succeeded */
  ERR_LEXICAL = 1,          /**< lexical error */
  ERR_SYNTAX = 2,           /**< syntax error */
  ERR_SEM_UNDEFINED = 3,    /**< undefined function, variable or type */
  ERR_SEM_REDEFINITION = 4, /**< redefinition of a function or variable */
  ERR_SEM_ARGUMENTS = 5,    /**< wrong number or type of arguments */
  ERR_SEM_TYPE = 6,         /**< type compatibility error */
  ERR_SEM_IMMUTABLE = 7,    /**< assignment to an immutable variable */
  ERR_SEM_OTHER = 10,       /**< other semantic error */
  ERR_INTERNAL = 99         /**< internal error, e.g. failed allocation */
} error_code_t;

/** Line number for errors without a position in the source program. */
#define LINE_UNKNOWN 0

/** Runtime error code of the target language (EXIT), not of the compiler. */
#define RUNTIME_ERROR 40

/**
 * @brief Prints an error to stderr, runs the cleanup and exits. Never returns.
 * @param code return code of the compiler
 * @param line line in the source program, or LINE_UNKNOWN
 * @param fmt  printf-style format string followed by its arguments
 */
_Noreturn void error_exit(error_code_t code, int line, const char *fmt, ...);

/**
 * @brief Sets the function that frees memory before exit (only one is kept)
 * @param fn cleanup function
 */
void error_register_cleanup(void (*fn)(void));

/**
 * @brief Allocates memory, ends with code 99 if it fails
 * @param size number of bytes
 * @return pointer to the allocated memory, never NULL
 */
void *error_malloc(size_t size);

/**
 * @brief Copies a string, ends with code 99 if it fails
 * @param src string to copy
 * @return new copy; the caller frees it with free()
 */
char *error_strdup(const char *src);

/**
 * @brief Resizes a block, ends with code 99 if it fails
 * @param ptr  block to resize, or NULL to allocate a new one
 * @param size new size in bytes
 * @return pointer to the resized block; it may differ from ptr
 */
void *error_realloc(void *ptr, size_t size);

#endif // ERROR_H