// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: stack.c
//
// Authors:
//	 Jakub Jastrabík (xjastrj00)

#include "stack.h"

stack_t *stack_init(void){
    stack_t *s = (stack_t*) malloc(sizeof(stack_t));
    if (s == NULL) {
        return NULL;
    }
    s->top = NULL;
    s->size = 0;
    return s;
}

bool stack_push(stack_t *s, void *data){
    if (s== NULL){
        return false;
    }
    stack_node_t *new_node = (stack_node_t*)malloc(sizeof(stack_node_t));
    if (new_node == NULL){
        return false;
    }

    new_node->data = data;
    new_node->next = s->top;
    s->top = new_node;
    s->size++;

    return true;
}

void *stack_pop(stack_t *s){
    if (s == NULL || s->top == NULL){
        return NULL;
    }
    stack_node_t *tmp = s->top;
    void *data = tmp->data;

    s->top = tmp->next;
    free(tmp);
    s->size--;

    return data;
}

void *stack_top(const stack_t *s) {
    if (s == NULL || s->top == NULL){
        return NULL;
    }
    return s->top->data;
}

bool stack_is_empty(const stack_t *s){
    if (s == NULL){
        return true;
    }
    return s->top == NULL;
}

void stack_free(stack_t *s){
    if (s == NULL){
        return;
    }

    stack_node_t *current = s->top;
    while (current != NULL){
        stack_node_t *next_node = current->next;
        free(current);
        current = next_node; 
    }
    free(s);
}

void stack_clear(stack_t *s){
    if (s==NULL)
    return;
    while (!stack_is_empty(s)){
        void *data = stack_pop(s);
    }
}