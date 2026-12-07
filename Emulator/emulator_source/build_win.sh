#!/bin/sh
# Cross-build cc784emu.exe with clang + lld-link; no Windows SDK or C runtime needed.
set -e
cd "$(dirname "$0")"
CFLAGS="--target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -fno-math-errno -DZ80_NO_STDIO -Wall -Wno-unused-function"
mkdir -p winbuild
for d in kernel32 user32 gdi32 comdlg32 shell32 winmm; do llvm-dlltool -m i386:x86-64 -d winbuild/$d.def -l winbuild/$d.lib; done
for f in z80 cc784 render win_main; do clang $CFLAGS -c $f.c -o winbuild/$f.obj; done
lld-link /nologo /Brepro /subsystem:windows /entry:WinMainCRTStartup /nodefaultlib /opt:ref /out:winbuild/cc784emu.exe \
  winbuild/z80.obj winbuild/cc784.obj winbuild/render.obj winbuild/win_main.obj \
  winbuild/kernel32.lib winbuild/user32.lib winbuild/gdi32.lib winbuild/comdlg32.lib winbuild/shell32.lib winbuild/winmm.lib
