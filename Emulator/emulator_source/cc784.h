/* ColorCells CC784 hardware model (portable C, no libc required). */
#ifndef CC784_H
#define CC784_H
#include <stdint.h>
#include "z80.h"

#define CC_COLS 84
#define CC_ROWS 7
#define CC_CHAIN 84            /* visible shift-chain length */
#define CC_COL_IS_RED(x) (((x) & 1) == 0)   /* LEDs alternate red, green, red... from the left */

typedef struct cc784 {
  z80 cpu;
  uint8_t rom[0x4000];
  uint8_t ram[0x800];
  uint32_t cpu_hz, int_hz, nmi_hz;
  uint64_t next_int, next_nmi;     /* in CPU cycles */
  /* I/O state */
  uint8_t latch;                   /* 8000h output latch */
  uint8_t fg;                      /* colour register: b4 flash, b3-2 red, b1-0 green */
  uint8_t chain_r[CC_CHAIN], chain_g[CC_CHAIN], chain_f[CC_CHAIN];  /* shift chain (0 = left) */
  uint8_t out_r[CC_CHAIN], out_g[CC_CHAIN], out_f[CC_CHAIN];        /* latched by OUT (80h) */
  uint8_t buzzer;                  /* A5 seen on last display write */
  uint64_t buzz_until;             /* cycle until which buzzer is on */
  uint8_t in_detect;               /* C0h bit0 level (0 = RS232 cable fitted) */
  uint8_t rx_level;                /* C0h bit3 level (serial RX line) */
  uint8_t in_b1, in_b2;            /* C0h bits 1,2 levels */
  /* LED integration */
  uint64_t last_flush, frame_start;
  float acc_r[CC_ROWS][CC_COLS], acc_g[CC_ROWS][CC_COLS];
  /* soft serial transmit queue (host -> sign) */
  const uint8_t *tx_data; uint32_t tx_len, tx_pos;
  uint64_t tx_next; int tx_bit; uint32_t baud;
  uint8_t ser_normal;              /* 0 = inverted TTL (original ROM), 1 = normal (patched ROM) */
  uint8_t tx_wait_echo;            /* host waits for the sign's echo before the next byte */
  uint64_t tx_timeout;
} cc784;

void cc784_init(cc784 *m, const uint8_t *rom, uint32_t romlen);
void cc784_run_cycles(cc784 *m, uint32_t cycles);
/* average brightness since last call, 0..1; r[][] is only non-zero on red columns, g[][] on green */
void cc784_take_frame(cc784 *m, float r[CC_ROWS][CC_COLS], float g[CC_ROWS][CC_COLS]);
void cc784_send_serial(cc784 *m, const uint8_t *data, uint32_t len);
void cc784_set_serial_sense(cc784 *m, int normal);
#endif
