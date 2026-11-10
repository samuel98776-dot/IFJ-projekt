// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: semantic.h
//
// Authors:
//	Anton Kučík (xkucika00)


#include "semantic.h"
#include "error.h"
#include "hashtable.h"
#include <stdlib.h>
#include <string.h>


typedef enum{
    FUNC_UNCHECKED,
    FUNC_IN_PROGRESS,
    FUNC_DONE
}FuncState;

typedef struct{
    Param *params;
    size_t param_count;
    DataType return_type;
    Node *def;
    FuncState state;
}FuncSymbol;


static Htable *functions = NULL;
static FuncSymbol *user_funcs = NULL;

void semantic_free(void){
    hashtable_destroy(functions);
    functions = NULL;
    free(user_funcs);
    user_funcs = NULL;
}

void semantic_analyze(Node *root){
    functions = hashtable_create();
    if(functions == NULL){
        error_exit(ERR_INTERNAL, LINE_UNKNOWN, "internal error");        
    }
    (void)root;
    semantic_free();
}