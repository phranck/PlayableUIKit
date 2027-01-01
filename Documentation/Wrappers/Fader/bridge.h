#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct demo_fader demo_fader;

demo_fader *demo_open(void);
void demo_close(demo_fader *fader);
float demo_level(const demo_fader *fader);
bool demo_step(demo_fader *fader, bool raise, double seconds);
size_t demo_bytes(void);
bool demo_paint(const demo_fader *fader, uint8_t *pixels, size_t capacity);
