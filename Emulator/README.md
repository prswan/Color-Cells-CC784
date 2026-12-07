# ColorCells CC784 emulation: standalone Windows emulator

This package emulates the CC784 main board: Z80, 27128 EPROM, battery-backed 6116 RAM, 8000h row latch, column serial chain, 1300 Hz tick, 60 Hz NMI, and the bit-banged 300 baud serial port. The emulated board runs an unmodified CC784 EPROM image and draws the 84 × 7 bicolour LED panel to look like the real sign (round red/green dies on a black panel, "COLOR CELLS" badge).

## Contents

| Path | What it is |
|---|---|
| `windows/cc784emu.exe` | Standalone Windows x64 emulator (40 KB, no installer, no runtime DLLs) |
| `windows/cc784.bin` | Demo-message EPROM (your `CC1` image). The exe loads it automatically from its own folder |
| `windows/sample_message.bin` | Drop it on the emulator window to program a 5-colour message over RS232 |
| `emulator_source/` | C source, Linux test harnesses and the cross-build script for the exe |
| `validation/` | `emu_demo.mp4` (the emulator running the demo) and `compare_real_vs_emu.mp4` (real sign vs emulator) |

## Standalone Windows emulator

Run `cc784emu.exe`. It loads `cc784.bin` from the same folder. Otherwise, pass a ROM path on the command line, or pick one in the file dialog.

```
cc784emu.exe [rom.bin] [-rs232] [-normalserial] [-tick HZ] [-cpu HZ]
```

| Option | Effect |
|---|---|
| `-rs232` | Start with the RS232 cable fitted to the rear socket, so the sign boots in RS232 mode instead of playing the demo |
| `-normalserial` | Use normal serial polarity, for the inverted-serial patched ROM. Without it the emulated port uses the original firmware's inverted logic |
| `-tick HZ` | Main interrupt rate (default 1300) |
| `-cpu HZ` | Z80 clock (default 4000000) |

| Key | Action |
|---|---|
| F1 | Help |
| F2 | Reset (RAM kept) |
| F3 | Cold start |
| F4 | Swap the rear socket between open (keypad mode, which plays the demo) and RS232 cable. This acts as a power cycle |
| F5 | Open another ROM |
| Space | Pause |
| Esc | Quit |

**Programming over RS232:** drop any file on the window. The emulator switches to RS232 mode, waits about 3 s for the firmware to boot, then sends the file at 300 baud 8N2. It waits for the sign's echo after each byte, as the manual requires; back-to-back bytes get dropped, on the real sign too. The sign echoes only in programming mode, so if no echo starts within about 250 ms the emulator sends the next byte anyway.

| Byte | Meaning |
|---|---|
| `01h` | Enter programming (the firmware maps it to the PROG key) |
| `0Eh` | Clear |
| `15h` + letter A–F | Foreground colour |
| `0Dh` | Run |

See `sample_message.bin`. Other codes are in the manual's ASCII table.

- **Patched ROM:** use `-normalserial` with your inverted-serial patched ROM.
- **Battery-backed RAM:** saved as `<rom>.nv` next to the ROM when you quit.
- **Beep code:** plays a short tone and shows "BEEP" on the bezel.

**RS232 limits:**

- **Echo not shown:** the emulator only detects the start of each echo, to pace sending. It doesn't decode or display the echoed characters, so check the result on the display.
- **No COM port link:** the emulated port can't connect to a real or virtual Windows COM port, so terminal programs and PC software can't drive it.
- **No typing:** input comes only from dropped files. Build a sequence in a hex editor and drop it on the window.

### Building

The exe is built with clang and lld-link against hand-written Win32 declarations, with no C runtime. The build is reproducible: run `emulator_source/build_win.sh` on Linux with clang, lld-link and llvm-dlltool. Windows SmartScreen may warn because the file is unsigned. The same core and renderer were run on Linux for every test below, and the Win32 struct layouts are checked against x64 sizes at compile time.

The Z80 core is superzazu/z80 (MIT licence, see `LICENSE.z80`), changed only to build without stdio and to use a 64-bit cycle counter (Windows `long` is 32-bit).

## Checking against your video

`validation/compare_real_vs_emu.mp4` stacks your recording (top) over the emulator (bottom), aligned on the first "THANK".

- **Sequence and colours:** the whole 42 s demo matches in sequence and colour: slashes, THANK YOU (red), FOR BUYING THE (yellow), NEW, multi-colour COLOR CELLS, CC700 SERIES, MULTI-COLOR DISPLAY, * MAGIC *, INSTANT COLOR PROGRAMMING, typed-in PROGRAMMABLE, GRAPHICS AND SOUNDS with beep, then the graphics.
- **Timing:** no visible drift over the clip. The emulated loop is 42.2 s against about 41 s in the video, which is within how precisely the aliased recording can be read.

## Hardware model (from ROM disassembly)

- **Interrupts:** IM 1 tick at 1300 Hz. This comes from the 300 baud soft UART, which uses 4/4/5 ticks per bit. NMI runs at 60 Hz; the firmware counts 60 per second for its clock.
- **Display scan:** each row takes three ticks. The ISR shifts 86 bytes into the chain using `OUT (40h|row)`, strobes `OUT (80h)`, and sets the row code in the 8000h latch. It then repeats the row with `OUT (48h|row)`.
- **Colours:** bytes with bit 7 set are colour codes `100F RRGG`, and each one shifts a blank spacer column. Pass 40h is lit for one tick and pass 48h for two, which gives the mixed colours:

| Code | Colour |
|---|---|
| 8C | Red |
| 8D | Orange |
| 8F | Yellow |
| 87 | Lime |
| 83 | Green |

- **Flash:** bit 4 marks flashing text. It is blanked while 8000h latch bit 7 is set (the firmware toggles that bit every 13 frames).
- **Buzzer:** A5 in the display write's port address.
- **Brightness:** LED brightness is the true time-average of row and pass on-time, so colour mixing, dimming and flash come from the firmware itself.

## Known gaps

- The crystal frequency and the exact interrupt sources weren't traced. 4 MHz and 1300 Hz are inferred; both are command-line options in the exe.
- The keypad, a serial shift-register chain on the rear socket, isn't emulated. Messages can be loaded over RS232 instead.
- The hardware for background colour codes (90h–93h, from the BACK command) isn't understood.
- The FORE "black" code 84 shows as dim red.
- The piezo frequency is a guess (2.4 kHz).
