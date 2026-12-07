/*
 * ColorCells CC784 hardware model.
 *
 * Memory : 0000-3FFF 27128 EPROM, 4000-7FFF 6116 SRAM (2K, mirrored),
 *          8000-BFFF output latch (b0-3 row code -> 74LS145, b4 TXD, b5 RTS, b6 kp, b7 heartbeat)
 * I/O    : 40-7F OUT column data byte  (A0-A2 = row bit select, A3 = colour pass, A5 = buzzer)
 *          80-BF OUT latch shifted column chain to LED drivers
 *          C0-FF IN  b0 keypad data / RS232 detect, b1 b2 enables, b3 RXD
 * Panel: 7 rows x 84 single-colour LEDs, red and green alternating (column 0 = red).
 * Column bytes with bit7 = 0 shift one LED column: bit[row] of the byte, lit when the
 * current colour code enables that column's colour (red or green) in the current pass.
 * Yellow/orange/lime come from the eye mixing neighbouring red and green LEDs (spatial)
 * and from the 1-tick / 2-tick colour passes (temporal: 1/3, 2/3, full brightness).
 * Bytes with bit7 = 1 are colour codes (and shift one blank spacer column):
 * 100F RRGG : RR/GG = red/green enable for pass 48h (high bit) and pass 40h (low bit),
 * F = flash attribute, blanked while latch bit 7 (toggled every 13 frames) is set.  Firmware sends pass 40h (lit 1 tick) then 48h (lit 2 ticks).
 */
#include "cc784.h"

static void cc_flush(cc784 *m) {
  uint64_t now = m->cpu.cyc;
  if (now <= m->last_flush) return;
  float dt = (float)(now - m->last_flush);
  m->last_flush = now;
  uint8_t code = m->latch & 0x0F;
  if (code < 1 || code > 7) return;          /* 145 outputs 0,8,9 unused / blank */
  int row = (code == 7) ? 0 : code;           /* row code 7 shows data bit 0 */
  int blank = m->latch & 0x80;              /* flash phase: hide columns with flash attribute */
  for (int x = 0; x < CC_COLS; x++) {
    if (blank && m->out_f[x]) continue;
    /* each column is ONE single-colour LED: even columns red, odd columns green
       (red at the left edge); only that colour's enable can light it */
    if (CC_COL_IS_RED(x)) { if (m->out_r[x]) m->acc_r[row][x] += dt; }
    else                  { if (m->out_g[x]) m->acc_g[row][x] += dt; }
  }
}

static uint8_t rd(void *u, uint16_t a) {
  cc784 *m = (cc784 *)u;
  if (a < 0x4000) return m->rom[a];
  if (a < 0x8000) return m->ram[a & 0x7FF];
  return 0xFF;
}

static void wr(void *u, uint16_t a, uint8_t v) {
  cc784 *m = (cc784 *)u;
  if (a < 0x4000) return;
  if (a < 0x8000) { m->ram[a & 0x7FF] = v; return; }
  if (a < 0xC000) {
    cc_flush(m);
    /* echo pacing: sign's TXD (b4) leaving the idle level = echo start bit */
    if (m->tx_wait_echo && (((v >> 4) & 1) != (m->ser_normal ? 1 : 0))) {
      m->tx_wait_echo = 0;
      m->tx_next = m->cpu.cyc + (uint64_t)m->cpu_hz * 12 / m->baud;   /* let the echo finish */
    }
    m->latch = v;
  }
}

static uint8_t pin(z80 *z, uint8_t port) {
  cc784 *m = (cc784 *)z->userdata;
  if ((port & 0xC0) == 0xC0)
    return (uint8_t)(0xF0 | (m->in_detect & 1) | ((m->in_b1 & 1) << 1) | ((m->in_b2 & 1) << 2) | ((m->rx_level & 1) << 3));
  return 0xFF;
}

static void pout(z80 *z, uint8_t port, uint8_t v) {
  cc784 *m = (cc784 *)z->userdata;
  switch (port & 0xC0) {
  case 0x40: {
    if (port & 0x20) m->buzz_until = m->cpu.cyc + m->cpu_hz / 50;
    int pass = (port >> 3) & 1, bit = port & 7;
    uint8_t r = 0, g = 0;
    if (v & 0x80) m->fg = v & 0x1F;      /* colour code: latch it; column shifts as blank spacer */
    else if (bit < 7 && ((v >> bit) & 1)) {
      r = pass ? (m->fg >> 3) & 1 : (m->fg >> 2) & 1;
      g = pass ? (m->fg >> 1) & 1 : m->fg & 1;
    }
    for (int x = 0; x < CC_CHAIN - 1; x++) {
      m->chain_r[x] = m->chain_r[x + 1]; m->chain_g[x] = m->chain_g[x + 1]; m->chain_f[x] = m->chain_f[x + 1];
    }
    m->chain_r[CC_CHAIN - 1] = r; m->chain_g[CC_CHAIN - 1] = g; m->chain_f[CC_CHAIN - 1] = (m->fg >> 4) & 1;
    break;
  }
  case 0x80:
    cc_flush(m);
    for (int x = 0; x < CC_CHAIN; x++) { m->out_r[x] = m->chain_r[x]; m->out_g[x] = m->chain_g[x]; m->out_f[x] = m->chain_f[x]; }
    break;
  default: break;
  }
}

void cc784_init(cc784 *m, const uint8_t *rom, uint32_t romlen) {
  uint8_t *p = (uint8_t *)m;
  for (uint32_t i = 0; i < sizeof(*m); i++) p[i] = 0;
  for (uint32_t i = 0; i < 0x4000; i++) m->rom[i] = romlen ? rom[i % romlen] : 0xFF;
  m->cpu_hz = 4000000; m->int_hz = 1300; m->nmi_hz = 60; m->baud = 300;
  m->in_detect = 0;   /* RS232 cable fitted: pin 9 tied to GND -> serial mode */
  m->rx_level = 0;    /* original firmware: idle line = 0 */
  m->in_b1 = 1; m->in_b2 = 1;
  z80_init(&m->cpu);
  m->cpu.read_byte = rd; m->cpu.write_byte = wr;
  m->cpu.port_in = pin; m->cpu.port_out = pout; m->cpu.userdata = m;
  m->next_int = m->cpu_hz / m->int_hz;
  m->next_nmi = m->cpu_hz / m->nmi_hz;
}

void cc784_set_serial_sense(cc784 *m, int normal) {
  m->ser_normal = normal ? 1 : 0;
  if (!m->tx_data || m->tx_pos >= m->tx_len) m->rx_level = m->ser_normal;   /* idle = mark */
}

void cc784_send_serial(cc784 *m, const uint8_t *data, uint32_t len) {
  m->tx_data = data; m->tx_len = len; m->tx_pos = 0; m->tx_bit = -1; m->tx_next = m->cpu.cyc;
}

static void serial_tick(cc784 *m) {
  if (!m->tx_data || m->tx_pos >= m->tx_len) return;
  if (m->tx_wait_echo) {
    if (m->cpu.cyc < m->tx_timeout) return;
    m->tx_wait_echo = 0; m->tx_next = m->cpu.cyc;                    /* no echo (not programming): carry on */
  }
  if (m->cpu.cyc < m->tx_next) return;
  uint32_t bitcyc = m->cpu_hz / m->baud;
  uint8_t mark = m->ser_normal ? 1 : 0, space = mark ^ 1;   /* original firmware: inverted TTL */
  uint8_t c = m->tx_data[m->tx_pos];
  if (m->tx_bit < 0) m->rx_level = space;                       /* start */
  else if (m->tx_bit < 8) m->rx_level = ((c >> m->tx_bit) & 1) ? mark : space;
  else m->rx_level = mark;                                      /* stop */
  m->tx_bit++;
  if (m->tx_bit > 10) {                                         /* 2 stop bits + gap done */
    m->tx_bit = -1; m->tx_pos++;
    m->tx_wait_echo = 1; m->tx_timeout = m->cpu.cyc + m->cpu_hz / 4;
  }
  if (m->tx_pos >= m->tx_len) m->rx_level = mark;
  m->tx_next += bitcyc;
}

void cc784_run_cycles(cc784 *m, uint32_t cycles) {
  uint64_t end = m->cpu.cyc + cycles;
  while (m->cpu.cyc < end) {
    if (m->cpu.cyc >= m->next_int) { z80_gen_int(&m->cpu, 0xFF); m->next_int += m->cpu_hz / m->int_hz; }
    if (m->cpu.cyc >= m->next_nmi) { z80_gen_nmi(&m->cpu); m->next_nmi += m->cpu_hz / m->nmi_hz; }
    serial_tick(m);
    z80_step(&m->cpu);
  }
}

void cc784_take_frame(cc784 *m, float r[CC_ROWS][CC_COLS], float g[CC_ROWS][CC_COLS]) {
  cc_flush(m);
  float total = (float)(m->cpu.cyc - m->frame_start);
  m->frame_start = m->cpu.cyc;
  float k = total > 0 ? (float)CC_ROWS / total : 0;
  for (int y = 0; y < CC_ROWS; y++)
    for (int x = 0; x < CC_COLS; x++) {
      float a = m->acc_r[y][x] * k, b = m->acc_g[y][x] * k;
      r[y][x] = a > 1 ? 1 : a; g[y][x] = b > 1 ? 1 : b;
      m->acc_r[y][x] = 0; m->acc_g[y][x] = 0;
    }
}
