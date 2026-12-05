#!/bin/sh
# Compare the original and binc Gaussian PDF on freshly compiled CPU models.
set -eu
tb=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp "$tb/reference/gaussian.mem" data.hex

build() {
    model=$1
    shift
    verilator --cc --exe --build --public-flat-rw --top-module top \
        --Mdir "$work/$model" -y "$tb/../rtl" "$@" "$tb/../rtl/top.sv" \
        "$tb/benchmarks/top-binc_pdf_tb.cpp"
}

run_pdf() {
    model=$1
    program=$2
    measurement=$3
    riscv64-unknown-elf-as -R -march=rv32i -mabi=ilp32 -o pdf.o "$tb/asm/$program.s"
    riscv64-unknown-elf-ld -melf32lriscv -e 0xBFC00000 -Ttext 0xBFC00000 -o pdf.elf pdf.o
    riscv64-unknown-elf-objcopy -O binary -j .text pdf.elf pdf.bin
    od -An -v -tx1 pdf.bin > program.hex
    echo "$model running $program"
    "$work/$model/Vtop" "$measurement"
}

build off
run_pdf off 5_pdf off.cycles
build on -GBINC_EN=1
run_pdf on 5_pdf on.cycles
run_pdf on 5_pdf_binc binc.cycles
baseline=$(cat off.cycles)
enabled=$(cat on.cycles)
optimized=$(cat binc.cycles)
if [ "$baseline" -ne "$enabled" ]; then
    echo "Switching on binc changed the original program from $baseline cycles to $enabled" >&2
    exit 1
fi
if [ "$optimized" -ge "$baseline" ]; then
    echo "Expected binc to beat $baseline cycles, measured $optimized" >&2
    exit 1
fi
echo "Gaussian PDF: $baseline cycles originally, $optimized with binc, $((baseline - optimized)) saved"
