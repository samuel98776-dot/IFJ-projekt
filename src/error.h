// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: error.h
//
// Authors:
//	Anton Kučík (xkucika00)

#ifndef ERROR_H
#define ERROR_H

#include <stddef.h>

// Navratove kody prekladaca podla sekcie 6 specifikacie
typedef enum {
  ERR_NONE = 0,
  ERR_LEXICAL = 1,
  ERR_SYNTAX = 2,
  ERR_SEM_UNDEFINED = 3,
  ERR_SEM_REDEFINITION = 4,
  ERR_SEM_ARGUMENTS = 5,
  ERR_SEM_TYPE = 6,
  ERR_SEM_IMMUTABLE = 7,
  ERR_SEM_OTHER = 10,
  ERR_INTERNAL = 99
} error_code_t;

// neznamy riadok; error_exit ho potom nevypise
#define LINE_UNKNOWN 0

// chybovy kod cieloveho jazyka nie je to kod prekladaca!!!!
#define RUNTIME_ERROR 40

// vezme chybovy kod, Vypise ERROR hlasku, uvolni pamat, ukonci preklad
_Noreturn void error_exit(error_code_t code, size_t line, const char *fmt, ...);

// nastavi funkciu, ktora pred ukoncenim uvolni pamat prekladaca
void error_register_cleanup(void (*fn)(void));

// allokuje velkost bajtov; ak zlyka skonci s kodom 99 -> nevracia NULL
void *error_malloc(size_t size);

// vytvori a vrati kopiu strinku src, uvolni ju volajuci cez free
char *error_strdup(const char *src);

// zmeni velkost bloku, vrateny ukazovatel sa moze lisit od povodneho ptr;
void *error_realloc(void *point, size_t size);
#endif