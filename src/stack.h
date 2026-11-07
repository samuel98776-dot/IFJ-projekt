// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: stack.h
//
// Authors:
//	 Jakub Jastrabík (xjastrj00)

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>

typedef struct StackNode {
  void *data;
  struct StackNode *next;
} StackNode;

typedef struct {
  StackNode *top;
  size_t size; // number of elements in stack
} Stack;

/**
 * @brief Initializes new stack
 * @return Pointer to newly created stack
 */
Stack *stack_init(void);

/**
 * @brief Pushes element on top of stack
 * @param s_ptr Pointer to stack
 * @param data Data to push
 * @return True when successful, false when the allocation fails
 */
bool stack_push(Stack *s_ptr, void *data);

/**
 * @brief Pops an element from stack
 * @param s_ptr Pointer to stack
 * @return Data from top
 */
void *stack_pop(Stack *s_ptr);

/**
 * @brief Return the element on top of the stack without removing it
 * @param s_ptr Pointer to stack
 * @return Data from top or NULL if the stack is empty
 */
void *stack_top(const Stack *s_ptr);

/**
 * @brief Looks if the stack is empty
 * @param s_ptr Pointer to stack
 * @return True if empty
 */
bool stack_is_empty(const Stack *s_ptr);

/**
 * @brief Frees and cancels the stack
 * @param s_ptr Pointer to stack
 */
void stack_free(Stack *s_ptr);

/**
 * @brief Clears the stack without deleting it
 * @param s_ptr Pointer to stack
 */
void stack_clear(Stack *s_ptr);

#endif // STACK_H