# Package A cross-tests for D

Run from the repository root with Python 3, Verilator, a C++ compiler and the same GNU RISC-V assembler tools used by `repo/tb/assemble.sh`.

```sh
repo/tb/integration/run_d_checks.py icache
repo/tb/integration/run_d_checks.py dashboard
repo/tb/integration/run_d_checks.py l2 --rtl ../Team16-l2/repo/rtl
```

The dashboard check also builds the original GoogleTest benchmark. If GoogleTest is installed outside the system search path, supply its include and linker flags through `GTEST_CFLAGS` and `GTEST_LIBS`. For the L2 check, point `--rtl` at a checkout of [PR #52](https://github.com/rchak07/Team16/pull/52). Each run creates fresh temporary build, firmware and simulation directories.

## Instruction cache

An independently generated 4 KiB byte image provides the expected little-endian word at each address. The refill model packs the line separately. The test checks all 1,024 words, 4,096 deterministic random fetches, all four word offsets, LRU eviction, same-line hits, a redirect during a refill, request stability through variable waits and one miss pulse per completed refill.

On split commit `2b357df`, Verilator 5.052 matched all words and observed 2,333 refills. With `ICACHE_EN=1`, the five supplied CPU programs returned their expected `a0` values. The Gaussian and triangle runs returned 15,363 and 39,404 in 256,345 and 651,487 cycles respectively.

## Headless dashboard reference

The headless probe computes its own core-0 counters from the RTL signals. The check runs independently of the Vbuddy dashboard and its launcher. For each cycle, it independently checks executed instructions using the execute-stage PC and derives mispredictions from actual and predicted directions and targets. An instruction held in EX counts when it advances. A reset or flush bubble carries a cleared PC+4, including when its synthetic NOP decodes as a register write.

For the three benchmark workloads, the probe takes the last change to `a0` as the measurement endpoint. It compares cycles, loads, refill completions, store acknowledgements and branch mispredictions with a fresh run of the team's unchanged `tests/top-benchmark_tb.cpp` on the same RTL. The last two columns are reference values calculated by the probe. CPI is truncated to hundredths, and the LED count is eight times the L1 data hit ratio rounded down.

| Workload | Cycles | Loads | L1 misses | Stores | EX instructions | Mispredicts | Reference CPI | Reference LED count |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| ADDI/BNE | 772 | 0 | 0 | 0 | 768 | 2 | 1.00 | 0 |
| Gaussian | 256300 | 30981 | 981 | 15619 | 124709 | 14 | 2.05 | 7 |
| Triangle | 651442 | 79063 | 2479 | 39660 | 317037 | 14 | 2.05 | 7 |

Checking the displayed values and button on the physical Vbuddy requires a separate run of Ilyas’s dashboard. Re-run this comparison after changing the stall protocol or memory ports.

## L2

The test runs all five supplied programs, both PDF datasets and a three-line conflict program in four configurations. At each latency it checks both L2 settings against the same architectural outputs and compares their L1 load, miss and store counts. The cycle totals below record the tested revision. PR #52 uses the default `main_mem.LATENCY` in two generate arms. The runner binds the requested latency on both instances in a temporary copy of `top.sv`. It exercises the PR's actual cache, core and memory RTL.

| Main memory latency | L2 | Conflict cycles | Gaussian cycles | Triangle cycles |
|---:|---|---:|---:|---:|
| 6 | off | 248 | 256309 | 651451 |
| 6 | on  | 164 | 256293 | 651451 |
| 12 | off | 392 | 355915 | 904291 |
| 12 | on  | 182 | 355875 | 904291 |

Measured at `b3a8417` on Verilator 5.052. The conflict program reads three addresses 1 KiB apart for eight rounds. Each access misses the two-way L1, while the three lines occupy separate L2 sets. All four configurations return `a0=248` with 24 loads, 24 L1 misses and zero stores. The Gaussian and triangle outputs also remain identical across all four configurations.
