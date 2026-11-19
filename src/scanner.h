// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: scanner.h
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#ifndef SCANNER_H
#define SCANNER_H

#include <stdint.h>
#include <stdio.h>

typedef enum {
  // identifikátori a špecialne tokeny
  TOK_IDENTIFIER,
  TOK_UNDERSCORE,
  TOK_MAIN_ANNOTATION,

  // tokeny pre kľúčové slová
  TOK_DEF,
  TOK_DO,
  TOK_DOUBLE,
  TOK_ELSE,
  TOK_IF,
  TOK_IMPORT,
  TOK_INT,
  TOK_RETURN,
  TOK_STRING,
  TOK_THEN,
  TOK_UNIT,
  TOK_VAL,
  TOK_VAR,
  TOK_WHILE,

  // tokey pre kľúčové slová - rozšírenia
  TOK_BOOLEAN,
  TOK_CASE,
  TOK_CLASS,
  TOK_EXTENSION,
  TOK_FOR,
  TOK_LIST,
  TOK_MATCH,
  TOK_TYPE,

  // tokeny Literálov
  TOK_WHOLE_NUM,
  TOK_DECIMAL_NUM,
  TOK_STRING_LIT,
  TOK_TRUE,
  TOK_FALSE,

  // tokeny pre interpolovany retazec
  TOK_INTERP_START,
  TOK_INTERP_PART,
  TOK_INTERP_END,

  TOK_PLUS,
  TOK_MINUS,
  TOK_MULTIPLY,
  TOK_DIVIDE,
  TOK_LESS,
  TOK_LESSQ,
  TOK_MORE,
  TOK_MOREQ, // MORE OR EQUAL
  TOK_EQUAL,
  TOK_UNEQUAL,

  // interpunkcie
  TOK_ASSIGN,
  TOK_COLON, // COLON - double dot
  TOK_COMMA,
  TOK_SEMICOLON,
  TOK_DOT,
  TOK_L_PTHESIS, //
  TOK_R_PTHESIS,

  // Operatory a interpunkcia rozšírenia
  TOK_EMARK, // !
  TOK_AND,   //&&
  TOK_OR,    // ||
  TOK_LARROW,
  TOK_RARROW,
  TOK_PIPE,   // zjednotenie typov
  TOK_CONCAT, // zjednotenie zoznamov
  TOK_LBRACKET,
  TOK_RBRACKET,

  // Riadky a koniec vstupu
  TOK_EOL,
  TOK_INDENT,
  TOK_DEDENT,
  TOK_EOF,
} TokenType;

typedef struct scanner scanner_t;

// AI: vygenerovala strukturu tokenu (typ, union s hodnotou, riadok a stlpec).
// Prompt: „Navrhni v C štruktúru token_t pre scanner jazyka IFJ26.
// Má obsahovať typ tokenu (enum TokenType), hodnotu literálu podľa špecifikácie
// (priložený screenshot)
// (Int ako 32-bitové celé číslo, Double, reťazec pre identifikátory a reťazcové
// literály) a riadok a stĺpec začiatku tokenu kvôli chybovým hláseniam.
// Hodnota má byť v unione, lebo token nesie vždy iba jeden typ hodnoty.“
typedef struct {
  TokenType type; // druh tokenu
  union {
    int32_t whole_num;  // TOK_WHOLE_NUM
    double decimal_num; // TOK_DECIMAL_NUM
    char *string;       // TOK_IDENTIFIER, TOK_STRING_LIT, TOK_INTERP_PART
                        // vlastní ho príjemca tokenu, ten ho aj uvoľní
  } value;
  size_t line;   // riadok začiatku tokenu, od 1
  size_t column; // stĺpec začiatku tokenu, od 1
} token_t;

scanner_t *scanner_create(FILE *input); // vytvorí scanner nad vstupom, pri
                                        // zlyhaní alokácie vráti NULL

// Pri lexikalnej chybe ukonči program rovno s kodom 1 cez error_exit z error.h
token_t get_next_token(
    scanner_t *s); // vráti ďalší token; reťazec v tokene vlastní príjemca

void token_free(token_t *t); // uvoľní reťazec, ak ho daný typ tokenu má, pri
                             // ostatných nerobí nič

void scanner_destroy(scanner_t *s); // uvoľní scanner, pri NULL nerobí nič
#endif