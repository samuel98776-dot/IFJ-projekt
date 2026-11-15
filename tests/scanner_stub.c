// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: scanner_stub.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

// AI-generated code:
// Prompt: "Write a scanner stub in C for testing my expression parser without
// the real scanner. get_next_token should return tokens from a global array
// set by the test, and token_free should do nothing, because the strings in
// the test tokens are constants."
// (+ attached scanner.h)

// Replaces scanner.c in the tests, so the expression parser can be tested
// on a fixed sequence of tokens.

#include "scanner.h"

// tokens returned by get_next_token, set by the test before parsing
token_t *stub_tokens = NULL;
// index of the next token to return
size_t stub_pos = 0;

/**
 * @brief Returns the next token from stub_tokens
 * @param s Scanner, not used
 * @return Token at stub_pos, stub_pos is then moved to the next one
 */
token_t get_next_token(scanner_t *s) {
  (void)s; // the stub does not use a real scanner
  return stub_tokens[stub_pos++];
}

/**
 * @brief Does nothing, the tokens of the tests own no memory
 * @param t Token, not used
 */
void token_free(token_t *t) {
  (void)t; // strings in test tokens are constants, nothing to free
}