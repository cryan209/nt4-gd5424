# NT4: 800×600×256 on the 512 KiB Compaq CL-GD5424
Tested 26 Dec 2026 in the isolated E15 ProSignia lab, original embedded VGA BIOS
and existing GD5424 core; original Windows NT4 driver restored from original
installation media. No physical machine was changed.

## Why the original driver stops at 16 colours
- 800×600×8 needs 480,000 bytes, fits in 524,288-byte VRAM with pitch 800.
  1024 pitch instead needs 614,400 bytes, which cannot fit.
- Native VBE 1.2 mode 103h (INT 10 4F00/01/02/03 returns AX=004F) reports
  800×600, 8bpp, 800-byte pitch, 4KiB bank granularity, 64KiB aperture and
  eight 64KiB blocks (512KiB). The boot-sector modeprobe.s writes eight
  successive 64KiB patterns; real guest screenshot and measured timing confirm
  an 800×600 8bpp screen. No ROM patch or memory enlargement.
- NT4 stock CIRRUS.SYS exposes valid 800×600×8 modes at 56/60/72Hz;
  stock VGA256.DLL rejects non-power-of-two pitch unless the whole bitmap fits
  in 64KiB (VA 5ff4a7ec). CIRRUS.DLL accelerated path requires different
  feature flags and isn't a valid substitute for GD5424.
- Simply accepting pitch 800 exposes the modes but NT4 Test fails:
  vga256's bank initialization at VA 5ff45eff correctly rejects a 32KiB
  step with 32KiB bank aperture when scanlines can straddle boundaries.
- Hardware uses dual 32KiB windows; GR0B=01 after boot (4KiB base units).
  Use an overlapping 16KiB bank step, preserving the two 32KiB apertures.
  Miniport advertises granularity 0x4000 and shifts bank number by 2 rather
  than 3 for the 4KiB hardware register path. Alternate 16KiB hardware path's
  shift becomes zero. For this local test optional planar acceleration is
  disabled so planar-bank granularity is not incorrectly reported.
  This is an experimental fixed-hash patch targeting GD5424, not a generalized
  driver for every Cirrus model. Other non-power-of-two small modes are not
  preserved by the experimental VGA256 filter. Do not use on unrelated cards.

## Reproduce
This is a source-only research patch for **exactly the original NT4 driver pair below**. No Windows or Compaq binaries are included. Obtain them from your own installation or media; do not use this on a different driver version.

From this directory, with original locally obtained files:
```
mkdir -p patched
python3 patch_vga256.py original/vga256.dll patched/vga256.dll
python3 patch_cirrus.py original/cirrus.sys patched/cirrus.sys
```
Scripts reject any other input SHA-256, refuse to overwrite files and recompute PE checksums. The exact original and resulting file hashes are in [SHA256SUMS.md](SHA256SUMS.md). Patched binary
files and original NT4 binaries are private, not for redistribution.
The original test helpers (`stage.c`, `stage_cirrus.c`) make backups and schedule the two files for replacement at restart. They assume an isolated NT4 install at `C:\WINNT` and a CD at `D:`. They are provided as test code, not universal installers. Build with the commands below; place the executables alongside the patched binaries on the guest CD. Run both helpers from an Administrator command prompt before restarting. **Two restarts are needed**: NT4 may load the miniport before session-manager applies the pending rename. From Display Properties → Settings → List All Modes select **800×600, 256 colours, 60 Hz**, then Test before Apply.

On physical hardware, first make an offline backup and have an NT4 recovery path ready. If needed, restore the original `C:\WINNT\SYSTEM32\vga256.dll` and `C:\WINNT\SYSTEM32\drivers\cirrus.sys` using the backups or offline media. Do not rely on the staging helpers to recover a different Windows installation. The patches are not signed or generally released drivers.

## Build test tools

With GNU i686-w64-mingw32 binutils/GCC:

```sh
mkdir -p build
for target in stage stage_cirrus gd5424_gdi_test; do
  subsystem=console
  [ "$target" != gd5424_gdi_test ] || subsystem=windows
  i686-w64-mingw32-gcc -march=i586 -mno-sse -mno-sse2 -mno-mmx -Os -s \
    -nostdlib -ffreestanding -fno-stack-protector -o build/$target.exe "$target.c" \
    -Wl,--entry,_mainCRTStartup,--subsystem,$subsystem,--major-subsystem-version,4,--minor-subsystem-version,0 \
    -lkernel32 -luser32 -lgdi32
done
i686-w64-mingw32-as --32 -o build/modeprobe.o modeprobe.s
i686-w64-mingw32-objcopy -O binary -j .text build/modeprobe.o build/modeprobe.bin
```

The 512-byte VBE probe is a standalone boot sector for an isolated VM or expendable boot disk; it does not modify the disk. The GDI test paints the desktop and writes its comparison report to `C:\VGATEST.TXT`, so save work and use a disposable guest. A successful run reports three zero-mismatch full-frame comparisons.

## Actual guest evidence
- Original VBE test: [VBE probe](evidence/vbe-103.png).
- Successful [Windows display test](evidence/800x600x256-overlap-test.png) and [applied desktop](evidence/800x600x256-desktop.png).
- Real 60Hz output: 800x600, 8bpp, 800-byte pitch (CRTC rowoffset=100);
  measured 39.992168 MHz clock, 37.871 kHz line, 60.305 Hz frame.
- GDI validation gd5424_gdi_test.c: every pixel of three full-frame transfers
  verified in the running guest. GDI solid rectangles, DIB upload/download,
  overlapping screen-to-screen copy: 0/480000 mismatches each (1,440,000 total).
  [Pixel comparison report](evidence/gdi-readback.png).
  Build with -march=i586 -mno-sse -mno-sse2 -mno-mmx for old Pentium support.
- NT4 restart returned to the 800x600x8bpp login screen with same measured
  timing; [reboot login](evidence/800x600x256-reboot-login.png).
- 56/72 Hz offered but not separately qualified; physical hardware testing
  remains outstanding. 1024×768×8 and 640×480×16-bit exceed 512KiB.
