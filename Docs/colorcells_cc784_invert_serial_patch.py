#!/usr/bin/env python3
"""Invert TX/RX bit sense in ColorCells CC784 ROM (CCNWV3). usage: patch.py in.bin out.bin"""
import sys

PATCHES = [
    # addr, original, new, comment
    (0x0019, bytes.fromhex('ff05ff05ff05ff05ff05ff'),
             bytes.fromhex('3a50420f3a7f41d8f610c9'),
     'new helper TXIDLE: LD A,(4250h); RRCA; LD A,(417Fh); RET C; OR 10h; RET '
     '(forces TXD latch bit4 = 1 = idle/mark whenever the transmitter is not busy)'),
    (0x12F2, bytes.fromhex('3a7f41'), bytes.fromhex('cd1900'),
     'serial ISR: LD A,(417Fh) -> CALL TXIDLE'),
    (0x1295, bytes.fromhex('f610'), bytes.fromhex('e6ef'),
     'TX start bit: OR 10h -> AND EFh (start bit now low)'),
    (0x12C1, bytes.fromhex('2004'), bytes.fromhex('2804'),
     'TX data bit: JR NZ -> JR Z (data 1 now drives bit4 high, 0 low)'),
    (0x12DE, bytes.fromhex('e6ef'), bytes.fromhex('f610'),
     'TX stop bits: AND EFh -> OR 10h (stop/idle now high)'),
    (0x1333, bytes.fromhex('c8'), bytes.fromhex('c0'),
     'RX idle hunt: RET Z -> RET NZ (start bit now detected as low)'),
    (0x1368, bytes.fromhex('2801'), bytes.fromhex('2001'),
     'RX data sample: JR Z -> JR NZ (high input now = data 1)'),
    (0x139C, bytes.fromhex('201d'), bytes.fromhex('281d'),
     'RX stop bit check: JR NZ -> JR Z (stop bit must now be high)'),
]

m = bytearray(open(sys.argv[1], 'rb').read())
assert len(m) == 0x4000
for a, old, new, c in PATCHES:
    assert len(old) == len(new)
    if m[a:a + len(old)] != old:
        sys.exit('mismatch at %04X: %s' % (a, m[a:a + len(old)].hex()))
    m[a:a + len(new)] = new
    print('%04X  %-24s -> %-24s %s' % (a, old.hex(' '), new.hex(' '), c))
open(sys.argv[2], 'wb').write(m)
print('ROM 16-bit byte sum (shown by self-test): %04X' % (sum(m) & 0xFFFF))
