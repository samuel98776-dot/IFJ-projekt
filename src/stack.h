// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: stack.h
//
// Authors:
//   Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>

/** @brief One node of the stack */
typedef struct StackNode {
  void *data;             // stored element
  struct StackNode *next; // node below this one
} StackNode;

/** @brief Stack implemented as a linked list of nodes */
typedef struct {
  StackNode *top; // node on top of the stack, NULL if empty
  size_t size;    // number of elements in stack
} Stack;

/**
 * @brief Creates a new empty stack
 * @return Pointer to the new stack
 * @note Ends the program with error 99 if the allocation fails
 */
Stack *stack_init(void);

/**
 * @brief Pushes element on top of stack
 * @param s Pointer to stack
 * @param data Data to push
 * @return True when successful, false if the stack is NULL
 * @note Ends the program with error 99 if the allocation fails
 */
bool stack_push(Stack *s, void *data);

/**
 * @brief Pops an element from stack
 * @param s Pointer to stack
 * @return Data from top or NULL if the stack is empty
 */
void *stack_pop(Stack *s);

/**
 * @brief Returns the element on top of the stack without removing it
 * @param s Pointer to stack
 * @return Data from top or NULL if the stack is empty
 */
void *stack_top(const Stack *s);

/**
 * @brief Looks if the stack is empty
 * @param s Pointer to stack
 * @return True if empty
 */
bool stack_is_empty(const Stack *s);

/**
 * @brief Frees the stack and all its nodes
 * @note Data stored in the nodes are not freed, the caller must free them
 * @param s Pointer to stack
 */
void stack_free(Stack *s);

/**
 * @brief Removes all nodes from the stack, the stack itself stays usable
 * @note Data stored in the nodes are not freed, the caller must free them
 * @param s Pointer to stack
 */
void stack_clear(Stack *s);

#endif // STACK_H