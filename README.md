# ASMBI

ASMBI (Assembly By an Idiot) is a small assembly-like language and emulator
written in C++. It gives you a compact way to experiment with registers,
memory, syscalls, function calls, symbolic memory addresses, branching, and a
simple pixel display.

Programs are written as `.asmbi` text files and run by the emulator. The
optional Raylib display provides a 128 × 64 RGB565 framebuffer and basic
keyboard input.

The syscall interface includes memory access and fill (`SAVE_MEMORY`,
`READ_MEMORY`, and `MEMSET`), bitwise and shift operations, console output, and
`WRITE_TILE` for drawing an 8 × 8 bitmap. For `WRITE_TILE`, `r1` is the
top-left framebuffer address, `r2`–`r5` hold the 64 bitmap bits in row-major
order (most-significant bit first), and `r6` is the RGB565 color. Set bits
write that color; clear bits leave the existing framebuffer pixels unchanged.
`MEMSET` fills the half-open address range `[r1, r2)` with the low 16 bits of
`r3`.

For the full build instructions, language reference, syscall list, memory map,
display behavior, and examples, see the [detailed documentation](./DOCS.md).
