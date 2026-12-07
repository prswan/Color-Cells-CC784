/* Portable software renderer: draws the CC784 sign into a 32-bit 0x00RRGGBB buffer. */
#include "render.h"

static float fsqrt(float x) { return __builtin_sqrtf(x); }

static void fill(uint32_t *buf, int x0, int y0, int x1, int y1, uint32_t c) {
  if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
  if (x1 > RENDER_W) x1 = RENDER_W; if (y1 > RENDER_H) y1 = RENDER_H;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) buf[y * RENDER_W + x] = c;
}

static const struct { char c; uint8_t g[5]; } font[] = {
  { 'C', { 0x3e, 0x41, 0x41, 0x41, 0x22 } }, { 'O', { 0x3e, 0x41, 0x41, 0x41, 0x3e } },
  { 'L', { 0x7f, 0x40, 0x40, 0x40, 0x40 } }, { 'R', { 0x7f, 0x09, 0x19, 0x29, 0x46 } },
  { 'E', { 0x7f, 0x49, 0x49, 0x49, 0x41 } }, { 'S', { 0x46, 0x49, 0x49, 0x49, 0x31 } },
  { '7', { 0x01, 0x71, 0x09, 0x05, 0x03 } }, { '8', { 0x36, 0x49, 0x49, 0x49, 0x36 } },
  { '4', { 0x18, 0x14, 0x12, 0x7f, 0x10 } }, { 'I', { 0x00, 0x41, 0x7f, 0x41, 0x00 } },
  { 'N', { 0x7f, 0x04, 0x08, 0x10, 0x7f } }, { 'T', { 0x01, 0x01, 0x7f, 0x01, 0x01 } },
  { 'A', { 0x7e, 0x11, 0x11, 0x11, 0x7e } }, { 'V', { 0x1f, 0x20, 0x40, 0x20, 0x1f } },
  { 'G', { 0x3e, 0x41, 0x49, 0x49, 0x7a } }, { 'H', { 0x7f, 0x08, 0x08, 0x08, 0x7f } },
  { 'Y', { 0x07, 0x08, 0x70, 0x08, 0x07 } }, { 'P', { 0x7f, 0x09, 0x09, 0x09, 0x06 } },
  { 'B', { 0x7f, 0x49, 0x49, 0x49, 0x36 } }, { 'U', { 0x3f, 0x40, 0x40, 0x40, 0x3f } },
  { 'D', { 0x7f, 0x41, 0x41, 0x22, 0x1c } }, { 'K', { 0x7f, 0x08, 0x14, 0x22, 0x41 } },
  { 'M', { 0x7f, 0x02, 0x0c, 0x02, 0x7f } }, { 'F', { 0x7f, 0x09, 0x09, 0x09, 0x01 } },
  { 'W', { 0x3f, 0x40, 0x38, 0x40, 0x3f } }, { 'X', { 0x63, 0x14, 0x08, 0x14, 0x63 } },
  { '1', { 0x00, 0x42, 0x7f, 0x40, 0x00 } }, { '2', { 0x42, 0x61, 0x51, 0x49, 0x46 } },
  { '3', { 0x21, 0x41, 0x45, 0x4b, 0x31 } }, { '0', { 0x3e, 0x51, 0x49, 0x45, 0x3e } },
  { '5', { 0x27, 0x45, 0x45, 0x45, 0x39 } }, { '6', { 0x3c, 0x4a, 0x49, 0x49, 0x30 } },
  { '9', { 0x06, 0x49, 0x49, 0x29, 0x1e } }, { ':', { 0x00, 0x36, 0x36, 0x00, 0x00 } },
  { '-', { 0x08, 0x08, 0x08, 0x08, 0x08 } }, { '.', { 0x00, 0x60, 0x60, 0x00, 0x00 } },
  { '/', { 0x20, 0x10, 0x08, 0x04, 0x02 } }, { 'Z', { 0x61, 0x51, 0x49, 0x45, 0x43 } },
  { 'J', { 0x20, 0x40, 0x41, 0x3f, 0x01 } }, { 'Q', { 0x3e, 0x41, 0x51, 0x21, 0x5e } },
};

void render_text(uint32_t *buf, int x, int y, int scale, const char *s, uint32_t col) {
  for (; *s; s++, x += 6 * scale) {
    char ch = *s;
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    for (unsigned f = 0; f < sizeof font / sizeof font[0]; f++) {
      if (font[f].c != ch) continue;
      for (int cx = 0; cx < 5; cx++)
        for (int cy = 0; cy < 7; cy++)
          if ((font[f].g[cx] >> cy) & 1)
            fill(buf, x + cx * scale, y + cy * scale, x + cx * scale + scale, y + cy * scale + scale, col);
    }
  }
}

void render_sign(uint32_t *buf, const float r[CC_ROWS][CC_COLS], const float g[CC_ROWS][CC_COLS], int beep) {
  fill(buf, 0, 0, RENDER_W, RENDER_H, 0x121214);
  fill(buf, PANEL_X - 6, PANEL_Y - 6, PANEL_X + CC_COLS * PITCH + 6, PANEL_Y + CC_ROWS * PITCH + 6, 0x040405);
  fill(buf, 0, RENDER_H - 16, RENDER_W, RENDER_H, 0x96989C);
  fill(buf, 0, RENDER_H - 16, RENDER_W, RENDER_H - 14, 0xCDCFD2);
  render_text(buf, RENDER_W - 26 - 11 * 12, PANEL_Y + CC_ROWS * PITCH + 16, 2, "COLOR CELLS", 0xE1E1E1);
  render_text(buf, PANEL_X, PANEL_Y + CC_ROWS * PITCH + 16, 2, "CC784", 0x6E6E73);
  if (beep) render_text(buf, PANEL_X + 90, PANEL_Y + CC_ROWS * PITCH + 16, 2, "BEEP", 0xD0A020);

  /* One single-colour LED per column: red and green alternate (CC_COL_IS_RED).
     Lit colour and the faint unlit die follow the LED's own colour, as on the real panel. */
  const float rad = 5.2f, halo = 9.5f;
  for (int y = 0; y < CC_ROWS; y++)
    for (int x = 0; x < CC_COLS; x++) {
      int red = CC_COL_IS_RED(x);
      float b = red ? r[y][x] : g[y][x];
      float lr = red ? 255.0f : 70.0f, lg = red ? 40.0f : 255.0f, lb = red ? 30.0f : 90.0f;   /* lit colour */
      float ur = red ? 58.0f : 14.0f, ug = red ? 12.0f : 46.0f, ub = red ? 10.0f : 24.0f;     /* unlit die */
      float cxf = PANEL_X + x * PITCH + PITCH * 0.5f, cyf = PANEL_Y + y * PITCH + PITCH * 0.5f;
      for (int py = (int)(cyf - halo); py <= (int)(cyf + halo); py++)
        for (int px = (int)(cxf - halo); px <= (int)(cxf + halo); px++) {
          if (px < 0 || py < 0 || px >= RENDER_W || py >= RENDER_H) continue;
          float dx = px + 0.5f - cxf, dy = py + 0.5f - cyf;
          float d = fsqrt(dx * dx + dy * dy), core = 0, glow = 0;
          if (d <= rad) core = (d > rad - 1.0f) ? (rad - d) : 1.0f;
          else if (d < halo) { float t = 1.0f - (d - rad) / (halo - rad); glow = 0.28f * t * t; }
          else continue;
          float lit = (core + glow) * b;
          float rr = lit * lr, gg = lit * lg, bb = lit * lb;
          if (core > 0 && b < 0.02f) { rr += core * ur; gg += core * ug; bb += core * ub; }
          uint32_t o = buf[py * RENDER_W + px];
          float nr = ((o >> 16) & 255) + rr, ng = ((o >> 8) & 255) + gg, nb = (o & 255) + bb;
          if (nr > 255) nr = 255; if (ng > 255) ng = 255; if (nb > 255) nb = 255;
          buf[py * RENDER_W + px] = ((uint32_t)nr << 16) | ((uint32_t)ng << 8) | (uint32_t)nb;
        }
    }
}
