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

/** @brief Types of tokens returned by the scanner */
typedef enum {
  // identifiers and special tokens
  TOK_IDENTIFIER,      /**< name, value.string */
  TOK_UNDERSCORE,      /**< _ */
  TOK_MAIN_ANNOTATION, /**< @main */

  // keywords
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

  // keywords of the extensions
  TOK_BOOLEAN,
  TOK_CASE,
  TOK_CLASS,
  TOK_EXTENSION,
  TOK_FOR,
  TOK_LIST,
  TOK_MATCH,
  TOK_TYPE,

  // literals
  TOK_WHOLE_NUM,   /**< Int, value.whole_num */
  TOK_DECIMAL_NUM, /**< Double, value.decimal_num */
  TOK_STRING_LIT,  /**< string without quotes and escapes, value.string */
  TOK_TRUE,
  TOK_FALSE,

  // interpolated string: START (PART | IDENTIFIER | expression)* END
  TOK_INTERP_START, /**< s" or s""" */
  TOK_INTERP_PART,  /**< text between interpolations, value.string */
  TOK_INTERP_END,   /**< closing " or """ */

  // operators
  TOK_PLUS,     /**< + */
  TOK_MINUS,    /**< - */
  TOK_MULTIPLY, /**< * */
  TOK_DIVIDE,   /**< / */
  TOK_LESS,     /**< < */
  TOK_LESSQ,    /**< <= */
  TOK_MORE,     /**< > */
  TOK_MOREQ,    /**< >= */
  TOK_EQUAL,    /**< == */
  TOK_UNEQUAL,  /**< != */

  // punctuation
  TOK_ASSIGN,    /**< = */
  TOK_COLON,     /**< : */
  TOK_COMMA,     /**< , */
  TOK_SEMICOLON, /**< ; */
  TOK_DOT,       /**< . */
  TOK_L_PTHESIS, /**< ( */
  TOK_R_PTHESIS, /**< ) */

  // operators and punctuation of the extensions
  TOK_EMARK,    /**< ! */
  TOK_AND,      /**< && */
  TOK_OR,       /**< || */
  TOK_LARROW,   /**< <- */
  TOK_RARROW,   /**< => */
  TOK_PIPE,     /**< | union of types */
  TOK_CONCAT,   /**< ++ concatenation of lists */
  TOK_LBRACKET, /**< [ */
  TOK_RBRACKET, /**< ] */

  // lines and end of input
  TOK_EOL,    /**< end of a line (not inside ( or [) */
  TOK_INDENT, /**< line is indented more than the previous level */
  TOK_DEDENT, /**< one indentation level ends */
  TOK_EOF,    /**< end of input */
} TokenType;

/** Scanner state, defined in scanner.c. */
typedef struct scanner scanner_t;

// AI: vygenerovala strukturu tokenu (typ, union s hodnotou, riadok a stlpec).
// Prompt: „Navrhni v C štruktúru token_t pre scanner jazyka IFJ26.
// Má obsahovať typ tokenu (enum TokenType), hodnotu literálu podľa špecifikácie
// (priložený screenshot)
// (Int ako 32-bitové celé číslo, Double, reťazec pre identifikátory a reťazcové
// literály) a riadok a stĺpec začiatku tokenu kvôli chybovým hláseniam.
// Hodnota má byť v unione, lebo token nesie vždy iba jeden typ hodnoty.“
/** @brief One token with its value and position */
typedef struct {
  TokenType type; /**< type of the token */
  union {
    int32_t whole_num;  /**< TOK_WHOLE_NUM */
    double decimal_num; /**< TOK_DECIMAL_NUM */
    char *string;       /**< TOK_IDENTIFIER, TOK_STRING_LIT, TOK_INTERP_PART;
                             owned by the receiver of the token */
  } value;
  size_t line;   /**< line where the token starts, from 1 */
  size_t column; /**< column where the token starts, from 1 */
} token_t;

/**
 * @brief Creates a scanner that reads from input
 * @param input source program
 * @return new scanner, or NULL if allocation fails
 */
scanner_t *scanner_create(FILE *input);

/**
 * @brief Reads the next token
 * @note On an error it ends the program through error_exit from error.h
 *       (code 1 for lexical errors, 2 for wrong indentation)
 * @param s scanner
 * @return next token; its string is owned by the caller (see token_free)
 */
token_t get_next_token(scanner_t *s);

/**
 * @brief Frees the string of a token if its type has one, otherwise nothing
 * @param t token, NULL does nothing
 */
void token_free(token_t *t);

/**
 * @brief Frees the scanner, the input file is not closed
 * @param s scanner, NULL does nothing
 */
void scanner_destroy(scanner_t *s);

#endif // SCANNER_H
