# NetOS

An original ARM64 operating system developed from scratch.

## Architecture

- AArch64 / ARMv8-A
- Cortex-A53 development target
- QEMU virt machine
- 512 MB virtual RAM

## Languages

- C11
- GNU AArch64 Assembly

## Development tools

- GCC
- GNU Binutils
- GNU Make
- QEMU
- GDB

## Current development objectives

1. Kernel initialization
2. UART hardware driver
3. Kernel logging
4. CPU diagnostics
5. Device-tree parsing
6. Exception infrastructure
7. Physical memory management
8. Virtual memory
9. Interrupt handling
10. Process scheduling
11. Networking
12. Filesystem
13. User-space applications

## Build

    make

## Inspect

    make check
    make inspect

## Run

    make run

NetOS is an independently developed operating system.
It does not use the Linux kernel.
