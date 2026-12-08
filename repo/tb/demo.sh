#!/bin/sh
# usage: ./demo.sh WBUF_EN
# runs the benchmark with one feature off then on
# works for ICACHE_EN, L2_EN, PREFETCH_EN, WBUF_EN, RAS_EN, GSHARE_EN
# dashboard.vlt keeps the wires the benchmark reads, whatever is switched on

echo "\n$1 off"
VFLAGS="vbuddy/dashboard.vlt" ./doit.sh tests/top-benchmark_tb.cpp | grep BENCH

echo "\n$1 on"
VFLAGS="vbuddy/dashboard.vlt -G$1=1" ./doit.sh tests/top-benchmark_tb.cpp | grep BENCH