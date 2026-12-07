/* write raw RGB24 frames (30 fps) of the rendered sign to stdout. usage: render_video rom seconds [skip_seconds] */
#include <stdio.h>
#include <stdlib.h>
#include "cc784.h"
#include "render.h"
static float R[CC_ROWS][CC_COLS], G[CC_ROWS][CC_COLS], SR[CC_ROWS][CC_COLS], SG[CC_ROWS][CC_COLS];
static uint32_t buf[RENDER_W * RENDER_H]; static uint8_t rgb[RENDER_W * RENDER_H * 3];
int main(int c, char **v) {
  static uint8_t rom[0x4000]; FILE *f = fopen(v[1], "rb"); if (!fread(rom, 1, 0x4000, f)) return 1; fclose(f);
  static cc784 m; cc784_init(&m, rom, 0x4000); m.in_detect = 1; m.in_b1 = 0;
  double skip = c > 3 ? atof(v[3]) : 0; int n60 = (int)((atof(v[2]) + skip) * 60);
  for (int i = 0; i < n60; i++) {
    cc784_run_cycles(&m, m.cpu_hz / 60); cc784_take_frame(&m, R, G);
    for (int y = 0; y < CC_ROWS; y++) for (int x = 0; x < CC_COLS; x++) { SR[y][x] = 0.3f * SR[y][x] + 0.7f * R[y][x]; SG[y][x] = 0.3f * SG[y][x] + 0.7f * G[y][x]; }
    if (i < skip * 60 || (i & 1)) continue;
    render_sign(buf, SR, SG, m.cpu.cyc < m.buzz_until);
    for (int k = 0; k < RENDER_W * RENDER_H; k++) { rgb[3*k] = buf[k] >> 16; rgb[3*k+1] = buf[k] >> 8; rgb[3*k+2] = buf[k]; }
    fwrite(rgb, 1, sizeof rgb, stdout);
  }
  return 0;
}
