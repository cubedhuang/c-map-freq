#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define ALIGN_UP_POW2(n, p) (((size_t)(n) + ((size_t)(p) - 1)) & (~((size_t)(p) - 1)))

#define ARENA_BASE_POS (sizeof(Arena))
#define ARENA_ALIGN (sizeof(void*))

typedef struct {
  size_t capacity;
  size_t pos;
} Arena;

Arena* arena_create(size_t capacity);
void arena_destroy(Arena* arena);
void* arena_push(Arena* arena, size_t size, bool non_zero);
void arena_pop(Arena* arena, size_t size);
void arena_pop_to(Arena* arena, size_t pos);
void arena_clear(Arena* arena);

#define PUSH_STRUCT(arena, T) ((T*)arena_push((arena), sizeof(T), false))
#define PUSH_STRUCT_NZ(arena, T) ((T*)arena_push((arena), sizeof(T), true))
#define PUSH_ARRAY(arena, T, n) ((T*)arena_push((arena), sizeof(T) * (n), false))
#define PUSH_ARRAY_NZ(arena, T, n) ((T*)arena_push((arena), sizeof(T) * (n), true))

Arena* arena_create(size_t capacity) {
  if (capacity < ARENA_BASE_POS) {
    return NULL;
  }

  Arena* arena = (Arena*)malloc(capacity);

  arena->capacity = capacity;
  arena->pos = ARENA_BASE_POS;

  return arena;
}

void arena_destroy(Arena* arena) {
  free(arena);
}

void* arena_push(Arena* arena, size_t size, bool non_zero) {
  size_t pos_aligned = ALIGN_UP_POW2(arena->pos, ARENA_ALIGN);
  size_t new_pos = pos_aligned + size;

  if (new_pos > arena->capacity) {
    return NULL;
  }

  arena->pos = new_pos;
  char* out = (char*)arena + pos_aligned;

  if (!non_zero) {
    memset(out, 0, size);
  }

  return out;
}

void arena_pop(Arena* arena, size_t size) {
  size = MIN(size, arena->pos - ARENA_BASE_POS);
  arena->pos -= size;
}

void arena_pop_to(Arena* arena, size_t pos) {
  size_t size = pos < arena->pos ? arena->pos - pos : 0;
  arena_pop(arena, size);
}

void arena_clear(Arena* arena) {
  arena_pop_to(arena, ARENA_BASE_POS);
}
