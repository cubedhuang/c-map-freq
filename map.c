#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

//! The lifetime of the string is up to the consumer.
typedef struct {
  const char *key;
  size_t value;
} MapEntry;

typedef struct {
  MapEntry *entries;
  size_t size;
  size_t capacity;
} Map;

#define MAP_BASE_CAPACITY 8
#define MAP_MAX_LOAD(capacity) ((capacity) * 3 / 4)

Map *map_init(void);
void map_destroy(Map *map);
MapEntry *map_find(Map *map, const char *key);
MapEntry *map_get(Map *map, const char *key);
bool map_put(Map *map, const char *key, size_t value);
bool map_grow(Map *map);

//! Jenkins one_at_a_time hash function with a single parameter
uint32_t hash(const char *key) {
  uint32_t hash = 0;
  while (*key) {
    hash += *key++;
    hash += hash << 10;
    hash ^= hash >> 6;
  }
  hash += hash << 3;
  hash ^= hash >> 11;
  hash += hash << 15;
  return hash;
}

Map *map_init(void) {
  Map *map = malloc(sizeof(Map));
  if (!map) {
    return NULL;
  }
  map->entries = NULL;
  map->size = 0;
  map->capacity = 0;
  return map;
}

void map_destroy(Map *map) {
  if (!map) {
    return;
  }
  free(map->entries);
  free(map);
}

//! Triangular probing.
//! Returns NULL if no possible entry was found.
//! Returns an entry with a NULL key if the key is not found, but a free entry
//! exists for that key.
MapEntry *map_find(Map *map, const char *key) {
  if (map->capacity == 0) {
    return NULL;
  }
  size_t i = hash(key) % map->capacity;
  for (size_t n = 0; n < map->capacity; n++) {
    MapEntry *entry = &map->entries[i];
    if (entry->key == NULL || strcmp(key, entry->key) == 0) {
      return entry;
    }
    i = (i + n + 1) % map->capacity;
  }
  return NULL;
}

MapEntry *map_get(Map *map, const char *key) {
  MapEntry *entry = map_find(map, key);
  if (!entry || entry->key == NULL) {
    return NULL;
  }
  return entry;
}

//! Returns whether the operation was successful.
bool map_put(Map *map, const char *key, size_t value) {
  if (map->size >= MAP_MAX_LOAD(map->capacity)) {
    if (!map_grow(map)) {
      return false;
    }
  }
  MapEntry *entry = map_find(map, key);
  if (!entry) {
    return false;
  }
  if (!entry->key) {
    entry->key = key;
    map->size++;
  }
  entry->value = value;
  return true;
}

//! Returns whether the operation was successful.
bool map_grow(Map *map) {
  size_t new_capacity = MAX(map->capacity * 2, MAP_BASE_CAPACITY);
  MapEntry *new_entries = calloc(new_capacity, sizeof(MapEntry));
  if (new_entries == NULL) {
    return false;
  }

  MapEntry *old_entries = map->entries;
  size_t old_capacity = map->capacity;

  map->entries = new_entries;
  map->size = 0;
  map->capacity = new_capacity;

  for (size_t i = 0; i < old_capacity; i++) {
    MapEntry *old_entry = &old_entries[i];
    if (old_entry->key != NULL) {
      bool ok = map_put(map, old_entry->key, old_entry->value);
      assert(ok);
    }
  }

  free(old_entries);
  return true;
}
