/* Linux: render the sign look at a given time to PPM. usage: render_test rom seconds out.ppm */
#include <stdio.h>
#include <stdlib.h>
#include "cc784.h"
#include "render.h"
static float R[CC_ROWS][CC_COLS], G[CC_ROWS][CC_COLS], SR[CC_ROWS][CC_COLS], SG[CC_ROWS][CC_COLS];
static uint32_t buf[RENDER_W * RENDER_H];
int main(int c, char **v) {
  static uint8_t rom[0x4000]; FILE *f = fopen(v[1], "rb"); if (!fread(rom, 1, 0x4000, f)) return 1; fclose(f);
  static cc784 m; cc784_init(&m, rom, 0x4000); m.in_detect = 1; m.in_b1 = 0;
  int frames = (int)(atof(v[2]) * 60);
  for (int i = 0; i < frames; i++) {
    cc784_run_cycles(&m, m.cpu_hz / 60); cc784_take_frame(&m, R, G);
    for (int y = 0; y < CC_ROWS; y++) for (int x = 0; x < CC_COLS; x++) { SR[y][x] = 0.3f * SR[y][x] + 0.7f * R[y][x]; SG[y][x] = 0.3f * SG[y][x] + 0.7f * G[y][x]; }
  }
  render_sign(buf, SR, SG, m.cpu.cyc < m.buzz_until);
  FILE *o = fopen(v[3], "wb"); fprintf(o, "P6 %d %d 255\n", RENDER_W, RENDER_H);
  for (int i = 0; i < RENDER_W * RENDER_H; i++) { fputc(buf[i] >> 16, o); fputc(buf[i] >> 8, o); fputc(buf[i], o); }
  fclose(o); return 0;
}
