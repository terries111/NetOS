#!/bin/bash

set -euo pipefail

KERNEL="build/netos.elf"

if [[ ! -f "$KERNEL" ]]; then
    echo "[ERROR] NetOS kernel not found."
    echo "Run make first."
    exit 1
fi

echo "======================================"
echo "          NETOS BINARY REPORT"
echo "======================================"

echo
echo "[1] Binary identification"

file "$KERNEL"

echo
echo "[2] ELF header"

readelf -h "$KERNEL"

echo
echo "[3] Loadable program segments"

readelf -l "$KERNEL"

echo
echo "[4] Section information"

readelf -S "$KERNEL"

echo
echo "[5] Important kernel symbols"

nm "$KERNEL" | grep -E \
    '_start|kernel_main|exception_vectors|__kernel_start|__kernel_end|__stack_top'

echo
echo "======================================"
echo "          INSPECTION COMPLETE"
echo "======================================"
