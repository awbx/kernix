# Kernix

A 32-bit x86 kernel written from scratch — no operating system underneath, no C
standard library, and no runtime dependencies. Built for 42's **Kernel From
Scratch** series, which runs from a bootable "hello world" all the way to a
small Unix-like OS.

**Currently at `v0.1.0` — KFS-1, *Grub, boot and screen*.**

## What works today

- Multiboot-compliant kernel booted by GRUB
- Custom linker script, loaded at 1 MiB
- VGA text-mode driver: 16 colours, scrolling, hardware cursor, `\n \r \t \b`
- 80×50 text mode with a built-in 8×8 font (80×25 also supported)
- A small kernel library (`libft`) — `strlen`, `strcmp`, `memcpy`, …
- Colour test: all 16 colours plus an animated pyramid

---

## Roadmap

Ten subjects, each one building on the last. One minor version per subject.

| Version | Subject | Title | What it adds | Status |
| --- | --- | --- | --- | --- |
| `0.1.0` | KFS-1 | Grub, boot and screen | Multiboot header, custom linker script, VGA text-mode screen interface, basic kernel library | ✅ Done |
| `0.2.0` | KFS-2 | GDT & Stack | A Global Descriptor Table at `0x00000800` (kernel/user code, data and stack), plus a tool to print the kernel stack | ⬜ Planned |
| `0.3.0` | KFS-3 | Memory | Enable paging, define kernel and user space, create/get pages, allocate–free–size for both virtual and physical memory, kernel panics | ⬜ Planned |
| `0.4.0` | KFS-4 | Interrupts | An Interrupt Descriptor Table, a signal-callback system, scheduling signals, register cleanup and stack saving before a panic, keyboard handling through the IDT | ⬜ Planned |
| `0.5.0` | KFS-5 | Processes | Process structures (PID, status, parent/children, stack and heap, signal queue, owner), `fork`, and the `wait` / `exit` / `getuid` / signal helpers | ⬜ Planned |
| `0.6.0` | KFS-6 | Filesystem | An IDE read/write interface, an ext2 reader (superblock, groups, inodes), a filesystem structure, and `cat` / `cd` / `pwd` in the console | ⬜ Planned |
| `0.7.0` | KFS-7 | Syscalls, Sockets and env | A syscall table with its ASM IDT callback, a working Unix environment, user accounts, inter-process sockets over syscalls, a Unix file hierarchy | ⬜ Planned |
| `0.8.0` | KFS-8 | Modules | An internal module API — creation, destruction, kernel↔module communication and configurable callbacks — proven with a keyboard module and a time module | ⬜ Planned |
| `0.9.0` | KFS-9 | ELF | An ELF parser and loader, executing ELF files through an `execve`-like syscall, and loading modules as ELF at run time | ⬜ Planned |
| `1.0.0` | KFS-10 | The END | A POSIX shell, a complete libc, and the basic Unix binaries (`cat`, `cp`, `ls`, `ps`, `kill`, `mkdir`, …) | ⬜ Planned |

### Versioning

Semantic-ish, anchored to the subjects:

- **Minor** — one per completed subject. KFS-*n* ships as `0.n.0`.
- **Patch** — fixes and improvements to an already-shipped subject: `0.1.1`, `0.1.2`, …
- **Major** — `1.0.0` marks KFS-10, the end of the series and a self-hosting OS.

Each completed subject is tagged in git:

```sh
git tag -a v0.1.0 -m "KFS-1: Grub, boot and screen"
git push origin v0.1.0
```

---

## Requirements

The kernel targets **i386 (32-bit x86)**, so it must be built with an
`i686-elf` cross-compiler — your system compiler produces binaries for your own
OS, which will not boot on bare metal.

| Tool | Used for |
| --- | --- |
| `i686-elf-gcc` | Compiling the C sources |
| `i686-elf-ld` (binutils) | Linking with our own linker script |
| `nasm` | Assembling `src/boot.asm` |
| `grub-file` | Verifying the Multiboot header |
| `grub-mkrescue` | Building the bootable ISO |
| `xorriso` | Required by `grub-mkrescue` to write the ISO |
| `qemu-system-i386` | Running the kernel |

### macOS

```sh
brew install i686-elf-binutils i686-elf-gcc i686-elf-grub
brew install nasm qemu xorriso
```

This installs the GRUB tools with an `i686-elf-` prefix, which is what the
Makefile expects by default. No further configuration is needed.

### Linux (Debian / Ubuntu)

```sh
sudo apt install nasm qemu-system-x86 xorriso mtools grub-common grub-pc-bin
```

The distribution packages provide `grub-file` and `grub-mkrescue` **without**
the `i686-elf-` prefix, so point the Makefile at them:

```sh
make run GRUB=grub-file MKISO=grub-mkrescue
```

Debian has no `i686-elf-gcc` package — you need to build the cross-compiler
once, following the [OSDev GCC Cross-Compiler
guide](https://wiki.osdev.org/GCC_Cross-Compiler), then make sure
`i686-elf-gcc` and `i686-elf-ld` are on your `PATH`.

> Built and tested on macOS (Apple Silicon) with QEMU. The Linux instructions
> follow from the same toolchain requirements but have not been verified here.

---

## Build and run

```sh
git clone git@github.com:awbx/kernix.git
cd kernix
make run
```

`make run` compiles the kernel, builds a bootable ISO, and launches it in
QEMU. You should see `42` and a colour test.

To quit, close the QEMU window, or press `Ctrl-C` in the terminal that
launched it.

### Make targets

| Target | What it does |
| --- | --- |
| `make` | Compile and link `kernel.bin` |
| `make check` | Verify `kernel.bin` is a valid Multiboot kernel |
| `make iso` | Build the bootable `kfs.iso` |
| `make run` | Boot the ISO in QEMU |
| `make debug` | Same, but paused waiting for GDB on port `1234` |
| `make clean` | Remove `build/` |
| `make fclean` | Also remove `kernel.bin` and `kfs.iso` |
| `make re` | `fclean` then rebuild |

### Debugging with GDB

`make debug` starts QEMU paused, with a GDB stub listening on port `1234`:

```sh
make debug                      # terminal 1 — QEMU waits
gdb kernel.bin                  # terminal 2
(gdb) target remote localhost:1234
(gdb) break kernel_main
(gdb) continue
```

This needs a GDB that can debug 32-bit x86. On Linux the system `gdb` will do.
On macOS there is no `i686-elf-gdb` formula, so either build one from source or
use QEMU's own inspection instead — `-monitor stdio` gives you `info registers`,
`x/` to dump memory, and `screendump` to capture the screen to a file.

---

## Configuration

Screen geometry is set at compile time and passed to the compiler as `-D`
flags. Override it on the command line:

```sh
make re VGA_HEIGHT=25    # 80x25, using the BIOS 8x16 font
make re VGA_HEIGHT=50    # 80x50, using the built-in 8x8 font (default)
```

The graphics card scans a fixed 720×400 pixels, so the row count is determined
by the height of a character cell: `400 / 16 = 25` rows, `400 / 8 = 50`. Any
other value fails to compile rather than producing a garbled screen.

---

## Project layout

```
├── Makefile              Build rules and screen geometry
├── linker.ld             Memory layout — where each section is placed
├── grub.cfg              The GRUB boot menu entry
├── include/
│   ├── types.h           u8/u16/u32 and friends — we have no <stdint.h>
│   ├── io.h              inb/outb — talking to hardware ports
│   ├── vga.h             The screen interface
│   ├── vga_font.h        Built-in 8x8 font
│   ├── libft.h           Our miniature standard library
│   └── demo.h            Colour test
└── src/
    ├── boot.asm          Multiboot header, stack setup, entry point
    ├── kernel.c          kernel_main
    ├── vga.c             VGA text-mode driver
    ├── vga_font.c        256 CP437 glyphs, 8 bytes each
    ├── demo.c            Colour bar and animated pyramid
    └── libft/
        ├── strings.c     strlen, strcmp, strncmp, strchr
        └── memory.c      memset, memcpy, memmove, memcmp
```

---

## License

[MIT](LICENSE) © 2026 Abdelhadi Sabani

The embedded font in `src/vga_font.c` is the IBM code page 437 8×8 bitmap
font, a de facto standard character set dating from the original IBM PC.
