#include <stdio.h>
#include <stdlib.h>

#include "arena.c"
#include "map.c"

char *read_file(Arena *arena, const char *path);
char *consume_token(Arena *arena, const char **source);
int compare_entries(const void *a, const void *b);

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <input.txt>\n", argv[0]);
    return 1;
  }

  Arena *string_arena = arena_create(MiB(16));
  const char *file = read_file(string_arena, argv[1]);

  Map *freq = map_init();
  if (freq == NULL) {
    return 1;
  }

  char *token;
  while ((token = consume_token(string_arena, &file))) {
    MapEntry *entry = map_get(freq, token);
    if (entry) {
      entry->value++;
    } else {
      map_put(freq, token, 1);
    }
  }

  printf("  Size: %zu\n", freq->size);
  printf("  Capacity: %zu\n", freq->capacity);

  qsort(freq->entries, freq->capacity, sizeof(*freq->entries), compare_entries);

  for (size_t i = 0; i < 100 && i < freq->capacity; i++) {
    if (freq->entries[i].key) {
      printf("    %s -> %zu\n", freq->entries[i].key, freq->entries[i].value);
    }
  }

  map_destroy(freq);
  arena_destroy(string_arena);

  return 0;
}

int compare_entries(const void *a, const void *b) {
  MapEntry *x = (MapEntry *)a;
  MapEntry *y = (MapEntry *)b;

  return y->value - x->value;
}

char *consume_token(Arena *arena, const char **source) {
  const char *current = *source;
  while (*current != '\0' &&
         (*current == '\n' || *current == ' ' || *current == '\t')) {
    current++;
  }

  size_t len = 0;
  while (current[len] != '\0' &&
         !(current[len] == '\n' || current[len] == ' ' || current[len] == '\t')) {
    len++;
  }

  if (!len) {
    return NULL;
  }

  char *token = (char *)arena_push(arena, len + 1, true);
  if (!token) {
    fprintf(stderr, "Out of memory");
    exit(1);
  }

  memcpy(token, current, len);
  token[len] = '\0';

  *source = current + len;
  return token;
}

char *read_file(Arena *arena, const char *path) {
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    fprintf(stderr, "Could not open file \"%s\".\n", path);
    exit(74);
  }

  fseek(file, 0L, SEEK_END);
  size_t file_size = ftell(file);
  rewind(file);

  char *buffer = (char *)arena_push(arena, file_size + 1, true);
  if (buffer == NULL) {
    fprintf(stderr, "Not enough memory to read \"%s\".\n", path);
    exit(74);
  }

  size_t bytes_read = fread(buffer, sizeof(char), file_size, file);
  if (bytes_read < file_size) {
    fprintf(stderr, "Could not read file \"%s\".\n", path);
    exit(74);
  }
  buffer[bytes_read] = '\0';

  fclose(file);
  return buffer;
}
