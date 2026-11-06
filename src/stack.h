// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: stack.h
//
// Authors:
//	 Jakub Jastrabík (xjastrj00)

#ifndef STACK_H
#define STACK_H

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct stack_node {
    void *data;
    struct stack_node *next;
} stack_node_t;

typedef struct {
    stack_node_t *top;
    int size;               //number of elements in stack
} stack_t;

/**
 * @brief Initializes new stack
 * @return Pointer to newly created stack
 */
stack_t *stack_init(void);

/**
 * @brief Pushes element on top of stack
 * @param s_ptr Pointer to stack
 * @param data Data to push
 * @return True when successful, false when the allocation fails
 */
bool stack_push(stack_t *s_ptr, void *data);

/**
 * @brief Pops an element from stack
 * @param s_ptr Pointer to stack
 * @return Data from top
 */
void *stack_pop(stack_t *s_ptr);

/**
 * @brief Looks if the stack is empty
 * @param s_ptr Pointer to stack
 * @return True if empty
 */
bool stack_is_empty(const stack_t *s_ptr);

/**
 * @brief Frees and cancels the stack
 * @param s_ptr Pointer to stack
 */
void stack_free(stack_t *s_ptr);

/**
 * @brief Clears the stack without deleting it 
 * @param s_ptr Pointer to stack
 */
void stack_clear(stack_t *s_ptr);

#endif