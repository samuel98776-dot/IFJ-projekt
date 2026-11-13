//Project: Implementation of a compiler for the imperative language IFJ26
//
//File: hashtable.c
//
//Authors:
//	Samuel Cagalinec (xcagals00)

#include "hashtable.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

static const size_t Default_Capacity = 53;
static const float Max_Load = 0.7;

typedef enum {
    HT_EMPTY,
    HT_TAKEN
}Slot_State;

typedef struct HT_Slot{
    Slot_State state;
    char *key;
    void *value;
}Slot;

struct Hashtable{
    Slot *slots;
    size_t capacity;
    size_t num_of_taken;
};

static size_t hash_key(const char *key){
    int i = 0;
    size_t value = 0;
    while(key[i] != '\0'){
        value = value * 31 + key[i];
        i++;
    }
    return value;
}

static size_t slot_finder(const Htable *t, const char *key){
    size_t start_index = hash_key(key) % t->capacity;
    size_t i = 0;
    while(i<t->capacity){
        if(t->slots[start_index].state == HT_TAKEN){
            if(strcmp(t->slots[start_index].key,key) == 0)
                return start_index;
        }
        else if(t->slots[start_index].state == HT_EMPTY)
            return start_index;
        start_index = (start_index + 1) % t->capacity;
        i++;
    }
    return t->capacity;
}

Htable* hashtable_create(void){
    Htable *t = malloc(sizeof(struct Hashtable));
    if(t == NULL)
        return NULL;

    t->slots = calloc(Default_Capacity, sizeof(struct HT_Slot));
    if(t->slots == NULL){
        free(t);
        return NULL;
    }
    t->capacity = Default_Capacity;
    t->num_of_taken = 0;

    return t;
}

void hashtable_destroy(Htable *t, void (*free_value)(void *)){
    if (t == NULL)
        return;

    for (size_t i = 0; i < t->capacity; i++) {
        if (free_value != NULL && t->slots[i].value != NULL)
            free_value(t->slots[i].value);
        free(t->slots[i].key);
    }

    free(t->slots);
    free(t);
}

//treba sa dohodnut ako riesit prazdnu tabulku (keby prisiel NULL)
size_t hashtable_count(const Htable *t){
    return t->num_of_taken;
}

void * hashtable_search(const Htable *t, const char *key){
    size_t sf = slot_finder(t,key);

    if(sf == t->capacity)
        return NULL;

    if(t->slots[sf].state == HT_TAKEN)
        return t->slots[sf].value;

    return NULL;
    
}

static bool rehash(Htable *t){
    size_t rehash_capacity = t->capacity *2;
    Slot *rehash_slot;
    size_t i = 0;
    size_t new_index;

    rehash_slot = calloc(rehash_capacity, sizeof(struct HT_Slot));
    if(rehash_slot == NULL)
        return false;
    
    while(i<t->capacity){
        if(t->slots[i].state == HT_TAKEN){
            new_index = hash_key(t->slots[i].key) % rehash_capacity;
            while(rehash_slot[new_index].state == HT_TAKEN){
                new_index = (new_index + 1) % rehash_capacity;
            }
            rehash_slot[new_index].key = t->slots[i].key;
            rehash_slot[new_index].value = t->slots[i].value;
            rehash_slot[new_index].state = HT_TAKEN;
        }
        i++;
    }
    free(t->slots);
    t->slots = rehash_slot;
    t->capacity = rehash_capacity;

    return true;
}

HT_Insert_Return_Values hashtable_insert(Htable *t, const char *key, void *value){
    size_t sf = slot_finder(t,key);
    if(sf == t->capacity)
        return HT_ALLOCATION_FAILURE;

    if(t->slots[sf].state == HT_TAKEN)
        return HT_KEY_ALREADY_EXISTS;

    if(t->slots[sf].state == HT_EMPTY){
        char *ckey = malloc(strlen(key)+1);
        if(ckey == NULL)
            return HT_ALLOCATION_FAILURE;
        strcpy(ckey,key);
        t->slots[sf].key = ckey;
        t->slots[sf].value = value;
        t->slots[sf].state = HT_TAKEN;
        t->num_of_taken++;
    }
    if(((double)t->num_of_taken/t->capacity)>Max_Load)
        rehash(t); 
    return HT_INSERTED;
    
}




    
