// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: expression.h
//
// Authors:
//   Matej Nunhardt (xnunham00)
//   Jakub Jastrabík (xjastrj00)

#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "ast.h"
#include "scanner.h"

/**
 * @brief Parses an expression with precedence analysis and builds its AST
 *
 * Supports binary operators, unary - and !, parentheses, the Unit literal (),
 * function calls with more argument lists (FUNEXP, PARAMLISTS), members
 * (VALMEM) and interpolated strings (INTERPOLATEDS). The expression ends with
 * the first token that cannot continue it (e.g. EOL, then, ',').
 *
 * @param scanner Scanner the tokens are read from
 * @param current In: current token (the first token of the expression if
 *                first is NULL). Out: first token after the expression.
 * @param first Token already read by the parser that starts the expression,
 *              or NULL. The function takes ownership of it.
 * @return Root node of the expression tree, types of the nodes are not set
 * @note Ends the program with error 2 on a syntax error
 */
Node *parse_expression(scanner_t *scanner, token_t *current, token_t *first);

#endif // EXPRESSION_H