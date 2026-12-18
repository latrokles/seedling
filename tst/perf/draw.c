/*
  compile with:
  clang|gcc -std=c99 -o3 draw.c -o draw
*/
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>

typedef uint32_t Color;
typedef int32_t i32;
typedef uint64_t u64;
typedef uint8_t u8;
typedef double f64;

#define MB 1000000

typedef struct MemoryArena {
  u64 capacity;
  u64 position;
  u8  *memory;
} MemoryArena;

MemoryArena *arena_create(u64 capacity) {
  MemoryArena *arena = malloc(sizeof(MemoryArena));
  assert(arena != NULL);

  arena->capacity = capacity;
  arena->position = 0;
  arena->memory = malloc((sizeof(u8)) * capacity);
  assert(arena->memory != NULL);

  memset(arena->memory, 0, capacity);
  return arena;
}

void *arena_push_nozero(MemoryArena *arena, u64 size) {
  assert(arena->position + size < arena->capacity);

  u8 *data = &arena->memory[arena->position];
  arena->position += size;

  return data;
}

void *arena_push(MemoryArena *arena, u64 size) {
  void *data = arena_push_nozero(arena, size);
  memset(data, 0, size);
  return data;
}

void arena_destroy(MemoryArena *arena) {
    free(arena->memory);
    free(arena);
}

typedef enum Palette {
  PALETTE_OPAQUE          = 0xFFFFFFFF,
  PALETTE_TRANSPARENT     = 0x00000000,
  PALETTE_BLACK           = 0x000000FF,
  PALETTE_WHITE           = 0xFFFFFFFF,
  PALETTE_RED             = 0xFF0000FF,
  PALETTE_GREEN           = 0x00FF00FF,
  PALETTE_BLUE            = 0x0000FFFF,
  PALETTE_CYAN            = 0x00FFFFFF,
  PALETTE_MAGENTA         = 0xFF00FFFF,
  PALETTE_YELLOW          = 0xFFFF00FF,
  PALETTE_PALE_YELLOW     = 0xFFFFAAFF,
  PALETTE_DARK_YELLOW     = 0xEEEE9EFF,
  PALETTE_DARK_GREEN      = 0x448844FF,
  PALETTE_PALE_GREEN      = 0xAAFFAAFF,
  PALETTE_MED_GREEN       = 0x88CC88FF,
  PALETTE_DARK_BLUE       = 0x000055FF,
  PALETTE_PALE_BLUE_GREEN = 0xAAFFFFFF,
  PALETTE_PALE_BLUE       = 0x0000BBFF,
  PALETTE_BLUE_GREEN      = 0x008888FF,
  PALETTE_GREY_GREEN      = 0x55AAAAFF,
  PALETTE_PALE_GREY_GREEN = 0x9EEEEEFF,
  PALETTE_YELLOW_GREEN    = 0x99994CFF,
  PALETTE_MED_BLUE        = 0x000099FF,
  PALETTE_GREY_BLUE       = 0x005DBBFF,
  PALETTE_PALE_GREY_BLUE  = 0x4993DDFF,
  PALETTE_PURPLE_BLUE     = 0x8888CCFF,

  PALETTE_NOT_A_COLOR     = 0xFFFFFF00,
  PALETTE_NO_FILL         = PALETTE_NOT_A_COLOR,
} Palette;

typedef struct Bitmap {
    Color *pixels;
    i32 w;
    i32 h;
} Bitmap;

Bitmap bitmap_create(MemoryArena *arena, i32 width, i32 height) {
  Color *pixels = arena_push(arena, (width * height * sizeof(Color)));
  return (Bitmap){
    .w = width,
    .h = height,
    .pixels = pixels,
  };
}

i32    bitmap_count_pixels(Bitmap *b) {
  return b->w * b->h;
}

void   bitmap_clear(Bitmap *b) {
  memset(b->pixels, 0x0, bitmap_count_pixels(b) * sizeof(Color));
}

void   bitmap_fill(Bitmap *b, Color color) {
  i32 len = b->w * b->h;
  i32 i = 0;
  while (i < len) {
    b->pixels[i++] = color;
  }
}

void   bitmap_fill_unrolled(Bitmap *b, Color color) {
  i32 len = bitmap_count_pixels(b);
  i32 i = 0;
  for (; i + 3 < len; i+= 4) {
    b->pixels[i]   = color;
    b->pixels[i + 1] = color;
    b->pixels[i + 2] = color;
    b->pixels[i + 3] = color;
  }

  // fill any remaining space
  for (; i < len; i++) {
    b->pixels[i] = color;
  }
}

void   bitmap_fill_memcpy(Bitmap *b, Color color) {
  i32 row[b->w];
  for (i32 x=0; x < b->w; x++) {
    row[x] = color;
  }

  for (i32 y=0; y < b->h; y++) {
    memcpy(b->pixels + (b->w * y), row, b->w * sizeof(Color));
  }
}

void profile_fill_vs_clear(Bitmap *b, i32 iterations) {
  struct timespec start_clear, end_clear;
  clock_gettime(CLOCK_MONOTONIC, &start_clear);

  for (int i=0; i < iterations; i++) {
    bitmap_clear(b);
  }

  clock_gettime(CLOCK_MONOTONIC, &end_clear);
  f64 spent_on_clear = (end_clear.tv_sec - start_clear.tv_sec) +
                       (end_clear.tv_nsec - start_clear.tv_nsec) / 1000000000.0;
  f64 avg_iteration = spent_on_clear / (f64)iterations;
  printf("clear: %f seconds for %d iterations, %f per iteration.\n",
	 spent_on_clear,
	 iterations,
	 avg_iteration);

  struct timespec start_fill, end_fill;
  clock_gettime(CLOCK_MONOTONIC, &start_fill);

  for (int j=0; j < iterations; j++) {
    bitmap_fill_memcpy(b, PALETTE_YELLOW);
  }

  clock_gettime(CLOCK_MONOTONIC, &end_fill);
  f64 spent_on_fill = (end_fill.tv_sec - start_fill.tv_sec) + (end_fill.tv_nsec - start_fill.tv_nsec) / 1000000000.0;
  avg_iteration = spent_on_fill / (f64)iterations;
  printf("fill: %f seconds for %d iterations, %f per iteration.\n",
	 spent_on_fill,
	 iterations,
	 avg_iteration);
}

int main(void) {
  MemoryArena *arena = arena_create(MB * 1);
  Bitmap b = bitmap_create(arena, 600, 400);
  i32 iterations = 20000;

  profile_fill_vs_clear(&b, iterations);
  arena_destroy(arena);
}
