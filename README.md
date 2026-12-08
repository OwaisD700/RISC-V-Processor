# Team 16 · RISC-V processor

We built a single-cycle RV32I processor in SystemVerilog and developed it into a five-stage pipeline with forwarding, hazard detection and branch recovery. The pipeline uses a two-way write-through data cache and a 16-entry branch target buffer.

The extended design supports two cores sharing memory, all eight RV32M operations and a custom histogram instruction. In the [dual-core test](repo/tb/asm/amo_counter.s), both cores incremented one shared counter 100 times each. The final count was **200**.

## Processor versions

| Version | Where to find it | Five supplied programs | F1 lights in simulation |
| --- | --- | --- | --- |
| Single-cycle RV32I | [`single-cycle-v1`](https://github.com/rchak07/Team16/tree/single-cycle-v1) | 5/5 passed | Passed with the later F1 test |
| Five-stage pipeline, cache and predictor | [`pipelined-cache-predictor`](https://github.com/rchak07/Team16/tree/pipelined-cache-predictor) | 5/5 passed | Passed |
| Extended design, default single-core settings | [`B-core-split` at `8cd875a`](https://github.com/rchak07/Team16/tree/8cd875a8c0a95c9dc541a1f8c5563dcf5c9c5533) | 5/5 passed | Passed |

We used the [later F1 test](repo/tb/tests/verify.cpp) with the original single-cycle RTL and assembly. The extended design also passed [37 individual RV32I instruction tests](repo/tb/tests/top-instructions_tb.cpp).

## Running the tests

Start at the root of a fresh extended-design checkout. We used Verilator 5.052, Make, a C++17 compiler, GoogleTest and GNU `riscv64-unknown-elf` binutils.

```sh
cd repo/tb
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17" bash doit.sh tests/verify.cpp
```

Check for **6 passed tests**. [Programs 1–5](repo/tb/asm) leave `254`, `1000`, `300`, `53` and `15363` in register `a0`, respectively. The [F1 lights](repo/tb/asm/f1.s) fill in sequence, clear together and restart.

Run F1 alone with `test_out/obj_dir/Vdut --gtest_filter=CpuTestbench.TestF1`. For Vbuddy, set the serial port in `vbuddy.cfg`, then run `./f1_vbuddy.sh` or `./pdf_vbuddy.sh gaussian` from `repo/tb`.

The [reference program](repo/tb/reference/Reference_Prog.md) groups 8-bit samples into 256 bins and sends the counts to `a0` for display on Vbuddy.

## Team contributions and results

### A · Ahsan Chaudhary — Instruction set and pipeline control

Ahsan expanded the decoder and immediate generator, implemented hazard detection and branch recovery, and preserved forwarded operands across memory stalls. He added `amoadd.w` decoding, RV32M execution and the `binc` instruction. He also [cross-tested the instruction cache, L2 and dashboard counters](repo/tb/integration/d-cross-tests.md).

| Program | Baseline cycles | With extension | Result |
| --- | ---: | ---: | --- |
| Multiply | 77 | 9 | 12,184,515 |
| Divide | 301 | 42 | 12,345 |
| Gaussian histogram | 256,300 | 210,211 | 17.98% fewer cycles |
| Triangle histogram | 651,442 | 533,230 | 18.15% fewer cycles |

The [arithmetic tests](repo/tb/run_m_benchmark.sh) compare software routines with RV32M. In the [histogram tests](repo/tb/benchmark_binc.sh), `binc` cut the loop from eight instructions to five. All 256 bins matched on both datasets. The table shows runs with the write buffer off. With it enabled, the [original loop was faster](docs/plan/phase3/README.md#evidence-we-will-show) because `binc` stores bypass the buffer.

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
