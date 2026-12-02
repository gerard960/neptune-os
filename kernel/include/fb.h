#ifndef NEPTUNE_FB_H
#define NEPTUNE_FB_H

#include "limine.h"
#include <stdint.h>

void fb_init(struct limine_framebuffer *fb);
void fb_clear(uint32_t color);
void fb_fill_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint32_t color);
void fb_set_colors(uint32_t fg, uint32_t bg);
void fb_putc(char c);
void fb_print(const char *str);

#endif
