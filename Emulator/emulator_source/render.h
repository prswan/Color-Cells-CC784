#ifndef CC784_RENDER_H
#define CC784_RENDER_H
#include <stdint.h>
#include "cc784.h"

#define PITCH 15
#define PANEL_X 26
#define PANEL_Y 34
#define RENDER_W (PANEL_X * 2 + CC_COLS * PITCH + 8)
#define RENDER_H (PANEL_Y + CC_ROWS * PITCH + 8 + 62)

void render_sign(uint32_t *buf, const float r[CC_ROWS][CC_COLS], const float g[CC_ROWS][CC_COLS], int beep);
void render_text(uint32_t *buf, int x, int y, int scale, const char *s, uint32_t col);
#endif
