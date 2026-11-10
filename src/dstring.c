// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: dstring.c
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include "dstring.h"
#include <stdlib.h>

static const size_t DSTRING_INIT_CAPACITY = 16;

bool dstring_init(dstring_t *ds){
    ds->data = malloc(DSTRING_INIT_CAPACITY * sizeof(char));
    if(ds->data == NULL)return false;

    ds->data[0] = '\0';
    ds->length = 0;
    ds->capacity = DSTRING_INIT_CAPACITY;
    return true;
}

bool dstring_append(dstring_t *ds, char c){
    char *helper_ds;
    if(ds->capacity == 0){ 
        helper_ds = realloc(ds->data, DSTRING_INIT_CAPACITY);
        if(helper_ds == NULL) return false;
        ds->data =  helper_ds;
        ds->capacity = DSTRING_INIT_CAPACITY;
    }
    if(ds->length+2 > ds->capacity){
        helper_ds = realloc(ds->data, 2*ds->capacity);
        if(helper_ds == NULL) return false;
        ds->data =  helper_ds;
        ds->capacity = 2 * ds->capacity;
    }
    ds->data[ds->length] = c;
    ds->length++;
    ds->data[ds->length] = '\0';
    return true;
}

char * dstring_take(dstring_t *ds){
    char * hlp_data = ds->data;
    ds->data = NULL;
    ds->length = 0;
    ds->capacity = 0;
    return hlp_data;
}

void dstring_free(dstring_t *ds){
    free(ds->data);
    ds->data = NULL;
    ds->length = 0;
    ds->capacity = 0;

}

