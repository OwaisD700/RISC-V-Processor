#!/bin/sh
# Compare the original and binc PDF programs on freshly compiled CPU models.
set -eu
tb=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

build() {
    model=$1
    shift
    verilator --cc --exe --build --top-module top \
        --Mdir "$work/$model" -y "$tb/../rtl" "$@" "$tb/../rtl/top.sv" \
        "$tb/benchmarks/pdf_histogram_probe.sv" \
        "$tb/benchmarks/top-binc_pdf_tb.cpp"
}

run_pdf() {
    model=$1
    program=$2
    expected_a0=$3
    measurement=$4
    riscv64-unknown-elf-as -R -march=rv32i -mabi=ilp32 -o pdf.o "$tb/asm/$program.s"
    riscv64-unknown-elf-ld -melf32lriscv -e 0xBFC00000 -Ttext 0xBFC00000 -o pdf.elf pdf.o
    riscv64-unknown-elf-objcopy -O binary -j .text pdf.elf pdf.bin
    od -An -v -tx1 pdf.bin > program.hex
    echo "$model running $program"
    "$work/$model/Vtop" "$expected_a0" "$measurement"
}

compare_pdf() {
    dataset=$1
    checksum=$2
    cp "$tb/reference/$dataset.mem" data.hex
    run_pdf off 5_pdf "$checksum" off.cycles
    run_pdf on 5_pdf "$checksum" on.cycles
    run_pdf on 5_pdf_binc "$checksum" binc.cycles
    baseline=$(cat off.cycles)
    enabled=$(cat on.cycles)
    optimized=$(cat binc.cycles)
    if [ "$baseline" -ne "$enabled" ]; then
        echo "Switching on binc changed $dataset from $baseline cycles to $enabled" >&2
        exit 1
    fi
    if [ "$optimized" -ge "$baseline" ]; then
        echo "Expected binc to beat $baseline cycles for $dataset, measured $optimized" >&2
        exit 1
    fi
    echo "$dataset PDF: $baseline cycles originally, $optimized with binc, $((baseline - optimized)) saved"
}

build off
build on -GBINC_EN=1
compare_pdf gaussian 15363
compare_pdf triangle 39404
