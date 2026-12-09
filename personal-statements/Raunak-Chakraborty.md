# Personal statement: Raunak Chakraborty
 
Team 16 - GitHub: rchak07
 
## Introduction
 
We built an RV32I processor in SystemVerilog: a single-cycle CPU, then a five-stage pipeline with a data cache and branch prediction, then an instruction cache, an L2 cache, a prefetcher, a write buffer and dual-core support.
 
In Phase 1 my package was C: the PC module, instruction memory, first top-level and the F1 program. In Phases 2 and 3 it was B: the pipelined top and stage registers, then in Phase 3 the core/top split, dual-core, amoadd.w and the write buffer. I owned top.sv and core.sv, reviewed every pull request that touched them, and tested my teammates' parts.
 
 
## What I contributed
 
1. **PC module and instruction memory (Phase 1).** A next-PC mux (2-bit PCSrc, jalr target), a 4 KB byte-addressed instruction memory at 0xBFC00000, the first top-level CPU and the F1 starting-light program.
 
   Proof: Commits [f94ebe8](https://github.com/rchak07/Team16/commit/f94ebe8), [02886f3](https://github.com/rchak07/Team16/commit/02886f3), [5d48db6](https://github.com/rchak07/Team16/commit/5d48db6), [1124ac2](https://github.com/rchak07/Team16/commit/1124ac2), [c179015](https://github.com/rchak07/Team16/commit/c179015), [2330cba](https://github.com/rchak07/Team16/commit/2330cba); Pull Request [#12](https://github.com/rchak07/Team16/pull/12)
 
2. **The pipeline (Phase 2).** Four stage registers with enable and flush, a register-file write bypass, and all five stages wired into the pipelined top with the hazard and redirect units. Then put the data cache into the pipeline and attached the branch predictor to fetch, which cut 1_addi_bne from 1278 to 772 cycles. Ilyas tested the stage registers.
 
   Proof: Commits [10f4c12](https://github.com/rchak07/Team16/commit/10f4c12), [ba5cc73](https://github.com/rchak07/Team16/commit/ba5cc73), [3c5c180](https://github.com/rchak07/Team16/commit/3c5c180), [81a6da6](https://github.com/rchak07/Team16/commit/81a6da6), [6e683e3](https://github.com/rchak07/Team16/commit/6e683e3), [d87f451](https://github.com/rchak07/Team16/commit/d87f451), [7ada897](https://github.com/rchak07/Team16/commit/7ada897), [6e39f3f](https://github.com/rchak07/Team16/commit/6e39f3f), [4dcc50c](https://github.com/rchak07/Team16/commit/4dcc50c); Pull Requests [#24](https://github.com/rchak07/Team16/pull/24), [#39](https://github.com/rchak07/Team16/pull/39)
 
3. **Tests for teammates' parts (Phases 1-2).** The ALU and register file (shift edges, signed/unsigned boundary, x0, reset state), pc_top (reset, redirect, prediction, priority, hold, stall) and the branch predictor (reset, allocation, hysteresis, aliasing, update).
 
   Proof: Commits [0e070ad](https://github.com/rchak07/Team16/commit/0e070ad), [52e5b06](https://github.com/rchak07/Team16/commit/52e5b06), [6378d4a](https://github.com/rchak07/Team16/commit/6378d4a), [5ed661c](https://github.com/rchak07/Team16/commit/5ed661c); Pull Requests [#18](https://github.com/rchak07/Team16/pull/18), [#35](https://github.com/rchak07/Team16/pull/35), [#36](https://github.com/rchak07/Team16/pull/36), [#44](https://github.com/rchak07/Team16/pull/44)
 
4. **Core split and dual-core (Phase 3).** Split the top into a core and a top, with the core exposing the memory link and Lock. N_CORES builds one core, or two cores and an arbiter. x4 resets to a HART_ID, amoadd.w goes through the read-modify-write sequencer and holds the arbiter with Lock, shared flags sit in an uncached window, and doit.sh takes VFLAGS. The shared-counter test (AmoCounterTest) passes on two cores.
 
   Proof: Commits [775fcee](https://github.com/rchak07/Team16/commit/775fcee), [7838419](https://github.com/rchak07/Team16/commit/7838419), [a4e2745](https://github.com/rchak07/Team16/commit/a4e2745), [a4fba7b](https://github.com/rchak07/Team16/commit/a4fba7b), [0b40ab5](https://github.com/rchak07/Team16/commit/0b40ab5), [ce85eea](https://github.com/rchak07/Team16/commit/ce85eea), [430a7a2](https://github.com/rchak07/Team16/commit/430a7a2); Pull Requests [#61](https://github.com/rchak07/Team16/pull/61), [#65](https://github.com/rchak07/Team16/pull/65)
 
5. **Write buffer.** A 4-entry FIFO that acknowledges a store early and drains it in the background. On Gaussian at the default settings it cut cycles by 29%, and by 31% with the prefetcher on.
 
   Proof: Commits [7c79389](https://github.com/rchak07/Team16/commit/7c79389), [dc60bd5](https://github.com/rchak07/Team16/commit/dc60bd5), [e45cf93](https://github.com/rchak07/Team16/commit/e45cf93); Pull Requests [#66](https://github.com/rchak07/Team16/pull/66), [#69](https://github.com/rchak07/Team16/pull/69)
 
6. **Tests for the Phase 3 parts.** The arbiter (9 tests), the prefetcher's refill controller (8 tests with it on, a pass-through test with it off), the RAS (6) and gshare (3), plus x4 = HART_ID in the register file test, each run with its switch on and off. I broke the RAS and gshare on purpose and the tests caught both.
 
   Proof: Commits [aa761cc](https://github.com/rchak07/Team16/commit/aa761cc), [8f267a9](https://github.com/rchak07/Team16/commit/8f267a9), [e83925f](https://github.com/rchak07/Team16/commit/e83925f), [8d3982c](https://github.com/rchak07/Team16/commit/8d3982c), [804563a](https://github.com/rchak07/Team16/commit/804563a); Pull Requests [#70](https://github.com/rchak07/Team16/pull/70), [#71](https://github.com/rchak07/Team16/pull/71), [#76](https://github.com/rchak07/Team16/pull/76)
 
7. **Integration.** Reviewed every pull request that touched top.sv or core.sv, kept interfaces.md current, and saved the old main as the branch pipelined-cached and made main match the final split branch.
 
   Proof: Commit [b695ea8](https://github.com/rchak07/Team16/commit/b695ea8); Pull Request [#77](https://github.com/rchak07/Team16/pull/77)
 
## Design decisions
 
- **Write buffer below the refill controller.** The controller blocks writes while it fetches a line, so a buffer above it would deadlock.
- **amoadd.w bypasses the buffer only when it is empty, and reads wait for it to empty.** Lock then covers the real write and store order is kept. The cost is that a load can wait behind buffered stores.
- **Non-coherent caches with an uncached window for shared flags.** Two cores share a counter without a coherence protocol.
- **Every feature behind a switch, off by default** (PREFETCH_EN, WBUF_EN, RAS_EN, GSHARE_EN, N_CORES = 1). With everything off the default tests and benchmark numbers match the baseline.
 
Proof: Commits [dc60bd5](https://github.com/rchak07/Team16/commit/dc60bd5), [a4e2745](https://github.com/rchak07/Team16/commit/a4e2745), [ce85eea](https://github.com/rchak07/Team16/commit/ce85eea), [0b40ab5](https://github.com/rchak07/Team16/commit/0b40ab5); Pull Request [#66](https://github.com/rchak07/Team16/pull/66)
 
## Mistakes and fixes
 
- **Self-assigned signal.** In core.sv I wrote assign WriteDone = WriteDone instead of RcWriteDone, and if (WBUF_EN) where lint needs == 1. I caught both in review before merging. Proof: Pull Request [#66](https://github.com/rchak07/Team16/pull/66)
- **Benchmark load count.** With the prefetcher on, the load count included its own reads. I changed the shared harness to count only the CPU's requests (RcReadReq) and told Ilyas. Proof: Commit [8fd6b1a](https://github.com/rchak07/Team16/commit/8fd6b1a)
- **Reverted merge.** Pull Request [#47](https://github.com/rchak07/Team16/pull/47) was merged into main and reverted. A plain merge of the split would not have restored it, because git treats it as already merged. I saved the old main as pipelined-cached, made main equal to the split with a merge that keeps the split's files, and copied across the one README row that only main had after checking with git diff. Proof: Commits [29177f0](https://github.com/rchak07/Team16/commit/29177f0), "Make main match B-core-split" [b695ea8](https://github.com/rchak07/Team16/commit/b695ea8)
 
## What I learned
 
- **Empty output is not a pass.** A grep on a failed build log and a git diff run from the wrong folder both printed nothing. Now I log output, check the PASSED count and run git from the repository root.
- **A test must be able to fail.** I broke the RAS and gshare on purpose to check the tests caught it. Proof: Pull Request [#76](https://github.com/rchak07/Team16/pull/76)
- **Ordering rules decide the gain.** Loads and atomics wait for the buffer, so only stores speed up, which was enough for 29% on Gaussian (about 15,600 stores). Proof: Pull Requests [#66](https://github.com/rchak07/Team16/pull/66), [#69](https://github.com/rchak07/Team16/pull/69)
 
## What I'd do differently
 
- Never revert a merge on main: fix forward on the branch and have one person merge into main.
- Write each module's tests, with its switch on and off, alongside the module rather than after it.
- Agree the benchmark's counting rules before adding a feature.

## Reflection

The part of the project I enjoyed most was the pipelining and forwarding. Building the stage registers and the bypass paths showed me in hardware how a processor gets faster, but also what it costs: every extra stage added hazards, forwarding paths and new ways for a bug to hide. That made me appreciate how hard it is to design deeper pipelines, and why each speed-up has to be weighed against the complexity it brings.

I also enjoyed writing the write buffer, where I built the FIFO myself with read and write pointers and then watched it cut the cycle count on Gaussian. The verification side was just as satisfying. I liked working through every case I could think of for each module, and checking that the tests could actually fail. Throughout, working as a team and keeping to our deadlines made the whole project run smoothly and made it an enjoyable and rewarding process.
 
## AI Declaration
 
While doing this project, I made use of Claude to support me. In terms of documentation I mainly used AI to assist me with the formatting and also to double check that I hadn't left anything out when I was writing my statements. I also used it to keep a track of all the aspects of the project I had worked on to make it easier for me to write the statements when the time came
 
I used AI to help with the thinking of how I could build certain modules towards the latter stages of the project when we were onto the extension tasks. In particular, within the `write-buffer` module used to temporarily store the stores from cache into memory to speed up the processor, I used AI to think about how I could implement a fixed size FIFO data structure using pointers which I eventually implemented. Also in terms of testing, as I was testing other people's modules, I used AI to gain a quick high-level understanding of what they were trying to achieve before I started writing testbench. After testing, I used AI to confirm whether I had exhaustively covered all the possible testcases. Had I missed something out, I immediately added the relevant testcase and retested.