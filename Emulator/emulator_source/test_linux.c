/* Linux test harness: run ROM headless, dump frames as PPM strip. */
#include <stdio.h>
#include <stdlib.h>
#include "cc784.h"

static float R[CC_ROWS][CC_COLS], G[CC_ROWS][CC_COLS];

int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: %s rom seconds outprefix [fps] [detect]\n", argv[0]); return 1; }
  static uint8_t rom[0x4000];
  FILE *f = fopen(argv[1], "rb"); size_t n = fread(rom, 1, sizeof rom, f); fclose(f);
  double secs = atof(argv[2]);
  int fps = argc > 4 ? atoi(argv[4]) : 10;
  static cc784 m;
  cc784_init(&m, rom, (uint32_t)n);
  if (argc > 5) m.in_detect = (uint8_t)atoi(argv[5]);
  if (argc > 6) m.in_b1 = (uint8_t)atoi(argv[6]);
  int frames = (int)(secs * fps);
  int S = 6;                                  /* pixels per LED */
  char name[512];
  for (int fr = 0; fr < frames; fr++) {
    cc784_run_cycles(&m, m.cpu_hz / fps);
    cc784_take_frame(&m, R, G);
    int every = argc > 7 ? atoi(argv[7]) : 1;
    if (fr % every) continue;
    snprintf(name, sizeof name, "%s%04d.ppm", argv[3], fr / every);
    FILE *o = fopen(name, "wb");
    fprintf(o, "P6 %d %d 255\n", CC_COLS * S, CC_ROWS * S);
    for (int y = 0; y < CC_ROWS * S; y++)
      for (int x = 0; x < CC_COLS * S; x++) {
        int lx = x / S, ly = y / S, inside = (x % S) && (y % S);
        float r = R[ly][lx], g = G[ly][lx];
        int cr = inside ? (int)(255 * r + 90 * g) : 0, cg = inside ? (int)(220 * g + 25 * r) : 0;
        if (cr > 255) cr = 255; if (cg > 255) cg = 255;
        if (inside && cr < 20 && cg < 20) { cr = 28; cg = 22; }
        fputc(cr, o); fputc(cg, o); fputc(inside ? 8 : 0, o);
      }
    fclose(o);
  }
  fprintf(stderr, "pc=%04X cyc=%lu latch=%02X fg=%02X mode=%02X\n", m.cpu.pc, m.cpu.cyc, m.latch, m.fg, m.ram[0x175]);
  return 0;
}
