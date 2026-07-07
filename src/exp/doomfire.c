/*
  doomfire.c

  an attempt to implement https://fabiensanglard.net/doom_fire_psx/index.html
  given what's available in seedling.
*/

#include <stdlib.h>

#include "base.h"
#include "draw.h"
#include "runtime-sdl.c"


#define WIDTH 600
#define HEIGHT 400
#define FIRE_HEIGHT 37

Color DOOM_FIRE_PALETTE[36] = {
  0x070707FF,
  0x1f0707FF,
  0x2f0f07FF,
  0x470f07FF,
  0x571707FF,
  0x671f07FF,
  0x771f07FF,
  0x8f2707FF,
  0x9f2f07FF,
  0xaf3f07FF,
  0xbf4707FF,
  0xc74707FF,
  0xDF4F07FF,
  0xDF5707FF,
  0xDF5707FF,
  0xD75F07FF,
  0xD7670FFF,
  0xcf6f0fFF,
  0xcf770fFF,
  0xcf7f0fFF,
  0xCF8717FF,
  0xC78717FF,
  0xC78F17FF,
  0xC7971FFF,
  0xBF9F1FFF,
  0xBF9F1FFF,
  0xBFA727FF,
  0xBFA727FF,
  0xBFAF2FFF,
  0xB7AF2FFF,
  0xB7B72FFF,
  0xB7B737FF,
  0xCFCF6FFF,
  0xDFDF9FFF,
  0xEFEFC7FF,
  0xFFFFFFFF,
};

u8 FIRE_VALUES[WIDTH * HEIGHT];

int main(void) {
  MemoryArena *arena = arena_create(5 * MB);
  Runtime r = runtime_create(arena, STRING8("doom-fire"), (Point){-1, -1}, WIDTH, HEIGHT, 1);

  // fill the bottom of the screen w/ white, this is the source of the fire
  for (i32 x = 0; x < WIDTH; x++) {
    FIRE_VALUES[(HEIGHT - 1) * WIDTH + x] = 35;
  }
  on_step(&r);

  r.on_step = on_step;
  runtime_start(&r);
  runtime_destroy(&r);
  arena_destroy(arena);
}

void on_step(Runtime *runtime) {
  // propage heat upwards by setting each row with the value below it - 1
  for (i32 x = 0; x < WIDTH; x++) {
    for (i32 y = HEIGHT - 1; y > HEIGHT - (FIRE_HEIGHT + 10); y--) {
      i32 from = y * WIDTH + x;
      u8 pixel = FIRE_VALUES[from];

      if (pixel == 0) {
	FIRE_VALUES[from - WIDTH] = 0;
        runtime->screen.pixels[from - WIDTH] = DOOM_FIRE_PALETTE[pixel];
      } else {
        i32 r = rand() % 3;
        i32 to   = from - r + 1;
        u8 palette_index = FIRE_VALUES[from] - (r & 1);
        // u8 palette_index = FIRE_VALUES[from] - 1;

        FIRE_VALUES[to - WIDTH] = palette_index;
        runtime->screen.pixels[to] = DOOM_FIRE_PALETTE[palette_index];
      }
   }
  }
  runtime_redisplay(runtime);
}
