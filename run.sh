#!/bin/bash

cd "$(dirname "$0")"

qemu-system-aarch64 \
    -machine virt,secure=off,virtualization=on,gic-version=2 \
    -cpu cortex-a53 \
    -smp 1 \
    -m 512M \
    -nographic \
    -no-reboot \
    -no-shutdown \
    -device loader,file=build/virt.dtb,addr=0x40100000 \
    -kernel build/netos.elf
