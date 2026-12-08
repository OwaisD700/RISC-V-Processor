# Team 16 · RISC-V processor

We built a single-cycle RV32I processor in SystemVerilog and developed it into a five-stage pipeline with forwarding, hazard detection and branch recovery. The pipeline incorporates a two-way set-associative write-through data cache and a 16-entry branch target buffer.

We extended the processor with an instruction cache, L2 cache, prefetcher, write buffer, return address stack and gshare branch predictor. The design also supports all eight RV32M operations, a custom histogram instruction (`binc`) and dual-core execution with shared memory.

In the [dual-core test](repo/tb/asm/amo_counter.s), both cores incremented a shared counter 100 times each, producing the expected final count of **200**.
## Processor versions

| Processor | Source | Supplied tests | F1 simulation | Reference PDF |
| --- | --- | --- | --- | --- |
| Single-cycle RV32I | [single-cycle-v1](https://github.com/rchak07/Team16/tree/single-cycle-v1) | 5/5 passed | Passed | Evidence pending |
| Five-stage pipeline with cache and predictor | [pipelined-cache-predictor](https://github.com/rchak07/Team16/tree/pipelined-cache-predictor) | 5/5 passed | Passed | Evidence pending |
| Extended processor | [main at f170dda](https://github.com/rchak07/Team16/tree/f170dda7d27081de1c5cc873ba02a4d8565b6756) | 5/5 passed | Passed | Evidence pending |

The single-cycle processor was verified using the [updated F1 testbench](repo/tb/tests/verify.cpp) with its original RTL and assembly. The extended processor was tested with its default single-core configuration and also passed all [37 individual RV32I instruction tests](repo/tb/tests/top-instructions_tb.cpp).

## Running the tests

### Requirements

- Verilator (tested with 5.052)
- GNU Make
- C++17 compiler
- GoogleTest with accessible headers and libraries
- GNU `riscv64-unknown-elf` binutils

Run the following commands from the repository root using a fresh checkout of the extended processor.

### Processor verification

```bash
cd repo/tb
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17" bash doit.sh tests/verify.cpp
```

The expected result is **6/6 tests passed**, covering the five supplied programs and the F1 starting lights.

| Test | Expected result in `a0` |
| --- | ---: |
| ADDI and BNE | 254 |
| LI and ADD | 1000 |
| LBU and SB | 300 |
| JAL and RET | 53 |
| Gaussian PDF checksum | 15363 |

### F1 starting lights

To rerun the [F1 program](repo/tb/asm/f1.s) independently after the verification command:

```bash
test_out/obj_dir/Vdut --gtest_filter=CpuTestbench.TestF1
```

The lights illuminate sequentially, clear simultaneously and repeat. The program uses a delay subroutine called through `JAL`.

### Additional verification

Run the following from `repo/tb`.

```bash
# 37 individual RV32I instruction tests
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17" bash doit.sh tests/top-instructions_tb.cpp

# Dual-core atomic counter test
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17 -GN_CORES=2" bash doit.sh optional/top-dualcore_tb.cpp

# RV32M arithmetic benchmarks
bash run_m_benchmark.sh

# Custom histogram instruction benchmarks
sh benchmark_binc.sh
```

### Vbuddy demonstrations

Set the serial port in `vbuddy.cfg` and run the following from `repo/tb`.

```bash
./f1_vbuddy.sh
./pdf_vbuddy.sh gaussian
./pdf_vbuddy.sh triangle
```

The [reference PDF program](repo/tb/reference/Reference_Prog.md) groups 8-bit samples into 256 histogram bins and outputs the distribution through register `a0` for display on Vbuddy.

## Team contributions and results

### A · Ahsan Chaudhary — Instruction set and pipeline control

Ahsan extended the instruction decoder and immediate generator to support the RV32I instruction set. For the pipelined processor, he implemented hazard detection, branch misprediction recovery and the preservation of forwarded operands during memory stalls.

Further contributions included `amoadd.w` decoding for atomic memory operations, all eight RV32M arithmetic operations and a custom `binc` instruction to accelerate histogram construction. He also [cross-tested the instruction cache, L2 cache and dashboard counters](repo/tb/integration/d-cross-tests.md).

#### Performance results

| Benchmark | Baseline cycles | Extended cycles | Cycle reduction |
| --- | ---: | ---: | ---: |
| Multiplication | 77 | 9 | 88.31% |
| Division | 301 | 42 | 86.05% |
| Gaussian histogram | 256,300 | 210,211 | 17.98% |
| Triangle histogram | 651,442 | 533,230 | 18.15% |

The [RV32M benchmarks](repo/tb/run_m_benchmark.sh) compare software arithmetic routines against their hardware equivalents using identical operands. Multiplication achieved an 8.56× speedup and division achieved a 7.17× speedup.

The [histogram benchmarks](repo/tb/benchmark_binc.sh) reduced the inner loop from eight instructions to five using `binc`. All 256 histogram bins matched the reference results for both datasets.

Cycle counts measure complete program execution from reset release until `a0` first reaches the expected result. The histogram measurements were taken with the write buffer disabled. With the write buffer enabled, the [original implementation performed better](docs/plan/phase3/README.md#evidence-we-will-show) because `binc` stores bypass the buffer.

### B · Raunak Chakraborty — Datapath and integration

<br><br><br>

### C · Owais — Memory and branch prediction

<br><br><br>

### D · Ilyas Ourida — Caches, verification and Vbuddy

<br><br><br>

## Submission documents

- [Personal statements](personal-statements/)
- [Team AI declaration](ai-declaration/README.md)
- [RTL file authors](repo/rtl/README.md)
