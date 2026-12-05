#!/usr/bin/env bash
# Run the two RV32I baselines with M disabled, then both pairs with M enabled.
set -euo pipefail
tb=$(cd "$(dirname "$0")" && pwd)
rtl="$tb/../rtl"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cd "$build"
ln -s "$tb/asm" asm
cp "$tb/assemble.sh" .

# The shared assembler targets RV32IM. Check the baseline sources also assemble
# under RV32I, so an accidental multiply or divide cannot enter the comparison.
for src in asm/m_bench_*_i.s; do
    riscv64-unknown-elf-as -march=rv32i -mabi=ilp32 "$src" -o baseline.o
done

cflags=${GTEST_CFLAGS:-}
libs=${GTEST_LIBS:--lgtest_main -lgtest -lpthread}
if command -v pkg-config >/dev/null && pkg-config --exists gtest_main; then
    cflags=${GTEST_CFLAGS:-$(pkg-config --cflags gtest_main)}
    libs=${GTEST_LIBS:-$(pkg-config --libs gtest_main)}
fi

for enabled in 0 1; do
    echo "M_EN=$enabled"
    verilator --cc --exe --build --trace -Wall -Wno-fatal --top-module top \
        --prefix Vdut --Mdir "obj_$enabled" "-GM_EN=$enabled" \
        -CFLAGS "-std=c++17${cflags:+ $cflags}" -LDFLAGS "$libs" -y "$rtl" "$rtl/top.sv" \
        "$tb/optional/top-m-benchmark_tb.cpp"
    if [[ $enabled == 0 ]]; then
        "./obj_$enabled/Vdut" --gtest_filter='*MultiplyShiftAndAdd:*DivideLongDivision'
    else
        "./obj_$enabled/Vdut"
    fi
done
