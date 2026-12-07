# Color Cells CC784 LED Sign: Reverse Engineering, ROM Hacking and Emulation

![The CC784 showing the custom Zaccaria message](Images/Color%20Cells%20CC784%20Zaccaria.png)

## Introduction

In December 2025 I bought a Color Cells CC784 scrolling LED sign from Goodwill for $15. Its display is 7 rows of 84 single-colour LEDs, red and green alternating, run by a Z80 CPU from a 27128 EPROM. Yellow, orange and lime are mixed by the eye: neighbouring red and green LEDs blur together at a distance, and the firmware sets each colour's brightness by how long it is lit. It came without its power supply and without the programming keypad, so there was no normal way to enter a message.

I wanted it to show a custom message at the [Northwest Pinball & Arcade Show](https://www.nwpinballshow.com/). With no keypad and no working RS232 link, I edited the sign's built-in demo message directly in the EPROM image. I then used Claude AI to find out why RS232 failed and to patch the firmware. Claude also built an emulator, so ROM changes can be tested on a PC before an EPROM is programmed.

## Hacking the demo message

The sign has two modes. With nothing plugged into its rear socket it starts in keypad mode and plays a demo message stored in the EPROM. With an RS232 cable it accepts messages from a PC. On the bench I could not get RS232 working; the reason turned out to be the inverted TTL logic described below. So I edited the demo message in the ROM itself.

I dumped the original EPROM ([`ROMs/CC784-P9N-US-0093`](ROMs/CC784-P9N-US-0093)) and edited the demo text at `35B0h`–`3640h` in a hex editor. In the ROM, text is plain ASCII. A byte with the top bit set is a colour code: `8C` red, `8D` orange, `8F` yellow, `87` lime, `83` green. Code `07` makes the sign beep. I made these changes:

- **New text:** "THANK YOU FOR BUYING THE NEW COLOR CELLS CC700 SERIES…" now reads *"THANK YOU for visiting the Northwest Pinball and Arcade Show featuring ZACCARIA VIDEO GAMES made in Italy from 1976 to 1986"*.
- **No beeps:** the beep codes in the graphics section that follows are now colour codes.
- **Same graphics:** the rest of the demo, including its user-defined graphics, is unchanged.

The result is [`ROMs/CC784-P9N-US-0093-NWPAS`](ROMs/CC784-P9N-US-0093-NWPAS). [`Docs/CC784-P9N-US-0093-NWPAS Patch.png`](Docs/CC784-P9N-US-0093-NWPAS%20Patch.png) shows the original and edited images side by side.

## Fixing RS232 with Claude AI

I gave Claude the PCB photos, my notes, the programming manual and the ROM dump, and it did the following. The full session is recorded in [`Docs/Color Cells CC784 AI Log.docx`](Docs/Color%20Cells%20CC784%20AI%20Log.docx).

1. **Memory map and serial port.** Claude wrote a Z80 disassembler and worked out the memory and I/O map: ROM, battery-backed RAM, the row latch, the column serial chain, the buzzer, and RS232 control, TX and RX. There is no UART chip. The sign sends and receives serial data in software (300 baud, 8N2), driven from a ~1.3 kHz interrupt, and the line uses inverted TTL logic. That is why a normal PC serial port could not talk to it.
2. **Inverted-serial patch.** Claude patched 22 bytes so TX and RX use normal serial polarity, including the start and stop bits. It also added a small routine that holds TX at idle, so a normal UART does not see a "break" at power-on. The patched ROM is [`ROMs/CC784-P9N-US-0093-NWPAS Inverted Serial.bin`](ROMs/CC784-P9N-US-0093-NWPAS%20Inverted%20Serial.bin), made by [`Docs/colorcells_cc784_invert_serial_patch.py`](Docs/colorcells_cc784_invert_serial_patch.py). The ROM self-test checksum changes from `EDD0` to `EC25`, so you can tell the two chips apart. So far the patch has been tested in the emulator, not on the sign.
3. **Partial schematic.** From photos of both sides of the board, Claude drew a 6-sheet schematic. Any part it had to infer, such as the crystal frequency, glue logic and most component values, is highlighted in red.
4. **Emulator.** Claude wrote a standalone Windows emulator. It runs unmodified CC784 ROM images and draws the LED panel to look like the real sign. A later update draws each column as a single red or green LED, as on the real panel; the first version had wrongly assumed bicolour LEDs. The emulator matches a video of the real sign's demo, in order and colour, over the whole 42-second loop. It can also program messages over an emulated RS232 link.
5. **Undocumented features.** Decoding the demo turned up firmware features the manual leaves out: user-defined characters, rainbow and hidden text, extra colours, a hidden self-test, accented and Greek characters, and a network packet format. Claude documented them for RS232 programming. The keypad material is in an appendix, because no keypad came with this sign.

## Testing ROM changes in the emulator

Program an EPROM only after a modified ROM runs correctly in the emulator:

1. Run [`Emulator/windows/cc784emu.exe`](Emulator/windows/). It loads `cc784.bin` (the original demo ROM) from its own folder. You can also pass a ROM path on the command line or open one with F5.
2. The demo plays as on the real sign with nothing in the rear socket.
3. To test RS232 programming, drop a file such as `sample_message.bin` on the window. Use `-normalserial` with the inverted-serial patched ROM.

[`Emulator/README.md`](Emulator/README.md) covers the keys, the command-line options, the serial protocol and the hardware model.

## Resources

### Documents ([`Docs/`](Docs/))

| File | Contents |
|---|---|
| [Color Cells CC784 Programming Guide.pdf](Docs/Color%20Cells%20CC784%20Programming%20Guide.pdf) | The original programming manual |
| [Color Cells CC784 Firmware Undocumented Programming Features.pdf](Docs/Color%20Cells%20CC784%20Firmware%20Undocumented%20Programming%20Features.pdf) | Firmware features missing from or different in the manual, for RS232 programming, with a keypad appendix |
| [Color Cells CC784 Partial Schematic.pdf](Docs/Color%20Cells%20CC784%20Partial%20Schematic.pdf) | 6-sheet schematic worked out from the board; uncertain parts are in red |
| [Color Cells CC784 AI Log.docx](Docs/Color%20Cells%20CC784%20AI%20Log.docx) | Record of the Claude AI sessions |
| [colorcells_cc784_invert_serial_patch.py](Docs/colorcells_cc784_invert_serial_patch.py) | Script that applies the inverted-serial patch to a ROM image |
| [CC784-P9N-US-0093-NWPAS Patch.png](Docs/CC784-P9N-US-0093-NWPAS%20Patch.png) | Hex-editor comparison of the original and NWPAS demo messages |

### ROM images ([`ROMs/`](ROMs/))

All three are 16 KB 27128 EPROM images.

| File | Contents |
|---|---|
| [CC784-P9N-US-0093](ROMs/CC784-P9N-US-0093) | Original firmware and demo message, as dumped |
| [CC784-P9N-US-0093-NWPAS](ROMs/CC784-P9N-US-0093-NWPAS) | Demo message rewritten for the Northwest Pinball & Arcade Show |
| [CC784-P9N-US-0093-NWPAS Inverted Serial.bin](ROMs/CC784-P9N-US-0093-NWPAS%20Inverted%20Serial.bin) | The NWPAS ROM with the serial-polarity patch, for use with a normal RS232 port |

### Emulator ([`Emulator/`](Emulator/))

| Path | Contents |
|---|---|
| [windows/](Emulator/windows/) | Standalone Windows emulator `cc784emu.exe`, the demo ROM and a sample RS232 message |
| [emulator_source/](Emulator/emulator_source/) | C source (Z80 core, hardware model, renderer, Win32 front end), test harnesses and the build script |
| [validation/](Emulator/validation/) | A video of the emulator running the demo, and one comparing it with the real sign |
| [README.md](Emulator/README.md) | Emulator documentation |

### Photos ([`Images/`](Images/))

| Photo | Shows |
|---|---|
| [Color Cells CC784.jpg](Images/Color%20Cells%20CC784.jpg) | Front of the sign |
| [Color Cells CC784 Zaccaria.png](Images/Color%20Cells%20CC784%20Zaccaria.png) | The sign running the NWPAS message |
| [Color Cells CC784 Model Label.jpg](Images/Color%20Cells%20CC784%20Model%20Label.jpg) | Model label |
| [Color Cells CC784 Controller PCB.jpg](Images/Color%20Cells%20CC784%20Controller%20PCB.jpg) | Z80 controller board |
| [Color Cells CC784 Battery Note.jpg](Images/Color%20Cells%20CC784%20Battery%20Note.jpg) | Note about the RAM backup battery |
| [Color Cells CC784 On the Bench.jpg](Images/Color%20Cells%20CC784%20On%20the%20Bench.jpg) | The sign on the bench |
| [Color Cells CC784 Initial Setup.jpg](Images/Color%20Cells%20CC784%20Initial%20Setup.jpg) | First power-up |
| [Color Cells CC784 Easy Programming Guide.jpg](Images/Color%20Cells%20CC784%20Easy%20Programming%20Guide.jpg) | Easy programming guide card |

## Credits

- **[grubbyhacker/cc784Arduino](https://github.com/grubbyhacker/cc784Arduino):** experimental Arduino code for driving the CC784. It first pointed out that the serial port uses inverted logic.
- **[Color Cells CC784 Repair/Restoration Log (Badcaps forum)](https://www.badcaps.net/forum/troubleshooting-hardware-devices-and-electronics-theory/general-electronics-technical-discussion/47305-color-cells-cc784-repair-restoration-log/page2):** another owner's repair and restoration notes for the same sign.
- **[Claude AI](https://claude.ai) (Anthropic):** ROM disassembly, the serial patch, the schematic, the emulator, and the undocumented-features document.
- **[superzazu/z80](https://github.com/superzazu/z80):** the Z80 CPU core in the emulator (MIT licence, see [`LICENSE.z80`](Emulator/emulator_source/LICENSE.z80)).

## License

The emulator source, scripts and documentation are released under the [MIT License](LICENSE). The Z80 core has its own MIT license. The CC784 firmware in the ROM images and the original programming manual belong to their manufacturer and are not covered. See [LICENSE](LICENSE) for details.
