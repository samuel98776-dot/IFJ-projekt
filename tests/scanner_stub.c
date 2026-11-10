// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: scanner_stub.c
//
// Authors:
//          Matej Nunhardt (xnunham00)

#include "scanner.h"

// tokens returned by get_next_token, set by the test before parsing
token_t *stub_tokens = NULL;
// index of the next token to return
size_t stub_pos = 0;

token_t get_next_token(scanner_t *s){
    (void)s; // the stub does not use real scanner
    return stub_tokens[stub_pos++];
}

void token_free(token_t *t) {
    (void)t; // strings in test tokens are constants, nothing to free
}