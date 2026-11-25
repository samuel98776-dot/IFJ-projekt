// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: hashtable.c
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include "hashtable.h"
#include "error.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/** Initial number of slots (a prime spreads the keys better). */
static const size_t Default_Capacity = 53;
/** Load factor above which the table doubles its capacity. */
static const float Max_Load = 0.7;

/** State of one slot; there is no delete, so no deleted state is needed. */
typedef enum { HT_EMPTY, HT_TAKEN } Slot_State;

/** One slot of the table. */
typedef struct HT_Slot {
  Slot_State state;
  char *key;   /**< own copy of the key */
  void *value; /**< value owned by the caller */
} Slot;

struct Hashtable {
  Slot *slots;         /**< array of capacity slots */
  size_t capacity;     /**< number of slots */
  size_t num_of_taken; /**< number of inserted keys */
};

/* Polynomial hash with base 31, overflow of size_t is intended. */
static size_t hash_key(const char *key) {
  int i = 0;
  size_t value = 0;
  while (key[i] != '\0') {
    value = value * 31 + key[i];
    i++;
  }
  return value;
}

/* Linear probing from the hash index. Returns the slot with the key, or the
 * first empty slot where it can be inserted, or capacity if neither exists. */
static size_t slot_finder(const Htable *t, const char *key) {
  size_t start_index = hash_key(key) % t->capacity;
  size_t i = 0;
  while (i < t->capacity) {
    if (t->slots[start_index].state == HT_TAKEN) {
      if (strcmp(t->slots[start_index].key, key) == 0)
        return start_index;
    } else if (t->slots[start_index].state == HT_EMPTY)
      return start_index;
    start_index = (start_index + 1) % t->capacity;
    i++;
  }
  return t->capacity;
}

/* memset makes every slot HT_EMPTY with NULL key and value. */
Htable *hashtable_create(void) {
  Htable *t = error_malloc(sizeof(struct Hashtable));

  t->slots = error_malloc(Default_Capacity * sizeof(struct HT_Slot));
  memset(t->slots, 0, Default_Capacity * sizeof(struct HT_Slot));

  t->capacity = Default_Capacity;
  t->num_of_taken = 0;

  return t;
}

/* Empty slots have NULL key and value, so they can be freed too. */
void hashtable_destroy(Htable *t, void (*free_value)(void *)) {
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

size_t hashtable_count(const Htable *t) { return t->num_of_taken; }

void *hashtable_search(const Htable *t, const char *key) {
  size_t sf = slot_finder(t, key);

  if (sf == t->capacity)
    return NULL;

  if (t->slots[sf].state == HT_TAKEN)
    return t->slots[sf].value;

  return NULL;
}

/* Doubles the capacity and moves the slots to new indexes. Keys and values
 * are moved, not copied, so only the old array is freed. */
static void rehash(Htable *t) {
  size_t rehash_capacity = t->capacity * 2;
  Slot *rehash_slot;
  size_t i = 0;
  size_t new_index;

  rehash_slot = error_malloc(rehash_capacity * sizeof(struct HT_Slot));
  memset(rehash_slot, 0, rehash_capacity * sizeof(struct HT_Slot));

  while (i < t->capacity) {
    if (t->slots[i].state == HT_TAKEN) {
      new_index = hash_key(t->slots[i].key) % rehash_capacity;
      while (rehash_slot[new_index].state == HT_TAKEN) {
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
}

HT_Insert_Return_Values hashtable_insert(Htable *t, const char *key,
                                         void *value) {
  size_t sf = slot_finder(t, key);
  if (sf == t->capacity)
    return HT_ALLOCATION_FAILURE;

  if (t->slots[sf].state == HT_TAKEN)
    return HT_KEY_ALREADY_EXISTS;

  if (t->slots[sf].state == HT_EMPTY) {
    char *ckey = error_strdup(key);
    t->slots[sf].key = ckey;
    t->slots[sf].value = value;
    t->slots[sf].state = HT_TAKEN;
    t->num_of_taken++;
  }
  // rehash keeps free slots, so slot_finder always finds one
  if (((double)t->num_of_taken / t->capacity) > Max_Load)
    rehash(t);
  return HT_INSERTED;
}
