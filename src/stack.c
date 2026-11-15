// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: stack.c
//
// Authors:
//   Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#include "stack.h"
#include "error.h"
#include <stdlib.h>

Stack *stack_init(void) {
  Stack *s = error_malloc(sizeof *s);
  s->top = NULL;
  s->size = 0;
  return s;
}

bool stack_push(Stack *s, void *data) {
  if (s == NULL) {
    return false;
  }
  StackNode *new_node = error_malloc(sizeof *new_node);
  new_node->data = data;
  new_node->next = s->top;
  s->top = new_node;
  s->size++;

  return true;
}

void *stack_pop(Stack *s) {
  if (s == NULL || s->top == NULL) {
    return NULL;
  }
  StackNode *tmp = s->top;
  void *data = tmp->data;

  s->top = tmp->next;
  free(tmp);
  s->size--;

  return data;
}

void *stack_top(const Stack *s) {
  if (s == NULL || s->top == NULL) {
    return NULL;
  }
  return s->top->data;
}

bool stack_is_empty(const Stack *s) {
  if (s == NULL) {
    return true;
  }
  return s->top == NULL;
}

void stack_free(Stack *s) {
  if (s == NULL) {
    return;
  }

  StackNode *current = s->top;
  while (current != NULL) {
    // save the next node before freeing the current one
    // after free(current) its next pointer can no longer be read
    StackNode *next_node = current->next;
    free(current);
    current = next_node;
  }
  free(s);
}

void stack_clear(Stack *s) {
  if (s == NULL) {
    return;
  }
  while (!stack_is_empty(s)) {
    stack_pop(s);
  }
}