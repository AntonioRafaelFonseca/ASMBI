# ASMBI

ASMBI (Assembly By an Idiot) is a small assembly-like language and emulator
written in C++. It gives you a compact way to experiment with registers,
memory, syscalls, function calls, symbolic memory addresses, branching, and a
simple pixel display.

Programs are written as `.asmbi` text files and run by the emulator. Each
source file starts with a line containing the path to a DEF file. The DEF file
maps names to source text using `(NAME)(VALUE)` entries:

```text
# examples/demo.def
(DISP_ADDR)(0xbffe)
(CLOCK_ADDR)(0x0)
(BG_ADDR)(0xbffd)
(INPUT_ADDR)(0x01)
(SOUND_ADDR)(0x02)
```

DEF paths may be absolute or relative to the `.asmbi` source file. The source
itself begins on the second line:

```asm
examples/demo.def
lbl main:
wr r1, DISP_ADDR
wr r0, 0
syscall
```

The optional Raylib display provides a 128 × 64 RGB565 framebuffer and basic
keyboard input. Memory-mapped sound is available at `SOUND_ADDR` (`0x0002`):
write a frequency in Hz there, or write `0` to silence it.

The syscall interface includes memory access and fill (`SAVE_MEMORY`,
`READ_MEMORY`, and `MEMSET`), bitwise and shift operations, console output, and
`WRITE_TILE` for drawing an 8 × 8 bitmap. For `WRITE_TILE`, `r1` is the
top-left framebuffer address, `r2`–`r5` hold the 64 bitmap bits in row-major
order (most-significant bit first), and `r6` is the RGB565 color. Set bits
write that color; clear bits leave the existing framebuffer pixels unchanged.
`MEMSET` fills the half-open address range `[r1, r2)` with the low 16 bits of
`r3`.

Syscall numbers are selected through `r0`. `SAVE_MEMORY` is syscall `1`, while
`PRINT_INT` is syscall `11`. This example stores `1562` at address `10`, reads
it back, and prints `1562`:

```asm
lbl main:
wr r0, 1
wr r1, 1562
wr r2, 10
syscall
wr r0, 11
wr r1, [10]
syscall
wr r0, 0
syscall
```

Print syscalls do not add a newline or separator, so consecutive outputs are
concatenated.

## Quick start

Requirements: Python and C++ tooling, plus a Raylib installation. Build on
Windows from the repository root:

```powershell
python .\compile.py
```

Run a source file with optional display and debug modes:

```powershell
.\main.exe .\examples\demo.asmbi
.\main.exe .\examples\pong.asmbi /D
.\main.exe .\examples\demo.asmbi /debug
.\main.exe .\examples\pong.asmbi /D /debug
```

`/D` opens the 128 × 64 display at 4× scale. `/debug` prints the labels and
token stream and enables Raylib trace logging.

For the full build instructions, language reference, syscall list, memory map,
display behavior, and examples, see the [detailed documentation](./DOCS.md).
