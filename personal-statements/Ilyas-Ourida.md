# Personal statement: Ilyas Ourida

Team 16 - GitHub: ilyasourida

## Introduction

Our team built a RISC-V (RV32I) processor in SystemVerilog. We started with a single-cycle CPU, developed it into a five-stage pipeline with a data cache and branch prediction, and later extended it with features such as an instruction cache, an L2 cache, a write buffer and dual-core support.

In Phase 1 my package was B: the ALU, the register file, the branch unit and the tests for each instruction. In Phases 2 and 3 my package was D: the data cache, the instruction cache, the L2 cache, the Vbuddy testbenches (F1 lights, the PDF plot and a performance dashboard) and the benchmark we used to measure the CPU's features. I also tested parts my teammates built and led the collection of evidence in the final week, recording Vbuddy videos showing each version of the processor running.

## What I contributed

1. Wrote the ALU (10 operations, 13 tests), the register file, the branch unit (one `BranchTaken` signal for all 6 branches) and added per-instruction tests covering the 37 RV32I instructions our CPU runs.

    Proof: Commits [882b331](https://github.com/rchak07/Team16/commit/882b331), [26eee4b](https://github.com/rchak07/Team16/commit/26eee4b), [67ca373](https://github.com/rchak07/Team16/commit/67ca373), [aabd88b](https://github.com/rchak07/Team16/commit/aabd88b), [a19cfb1](https://github.com/rchak07/Team16/commit/a19cfb1)

2. Designed and wrote the data cache (2-way set associative, write-through, LRU) and tested it with 17 unit tests. In the pipeline it cut Gaussian from 498,041 to 288,041 cycles at memory latency 6 (42% fewer).

    Proof: Commits [7535992](https://github.com/rchak07/Team16/commit/7535992), [42af742](https://github.com/rchak07/Team16/commit/42af742)

3. Added an instruction cache and an L2 cache with unit tests, designing the test cases first. Both sit behind on/off switches, and all 57 CPU tests pass with each switch on and off.

    Proof: Pull Requests [#51](https://github.com/rchak07/Team16/pull/51), [#52](https://github.com/rchak07/Team16/pull/52)

4. Wrote the benchmark the team used to measure the CPU's features and added a second version for the `binc` instruction. It counts cycles, loads, misses, stores and mispredicts from inside the CPU without adding counters to the RTL, and I used it to measure the data cache, branch predictor, prefetcher, L2, write buffer and `binc`.

    Proof: Commit [42af742](https://github.com/rchak07/Team16/commit/42af742)

5. Wrote three Vbuddy testbenches from the lab files: F1 lights, the PDF plot and a live dashboard showing CPI, hit rate and mispredicts, and ran them on a Vbuddy. Later added feature switches to the dashboard, so it can show any feature off and on.

    Proof: Commits [e03e92f](https://github.com/rchak07/Team16/commit/e03e92f), [ecf936d](https://github.com/rchak07/Team16/commit/ecf936d)

6. Led the evidence in the final week, filming F1 and the PDF plot on all three versions of the processor and the dashboard with the write buffer off and on. Added a demo script that runs the benchmark with any feature off, then on.

    Proof: Commits [7f653a4](https://github.com/rchak07/Team16/commit/7f653a4), [317d625](https://github.com/rchak07/Team16/commit/317d625)

7. Tested my teammates' parts: Ahsan's control unit and sign extend with 19 tests, and Raunak's stage registers with 18, as well as his forwarding, write buffer and two-core counter. I checked the control unit, sign extend and stage register tests by breaking copies of their designs on purpose, and the tests caught every bug I added: 2 in Ahsan's design and 6 in Raunak's.

    Proof: Pull Requests [#16](https://github.com/rchak07/Team16/pull/16), [#24](https://github.com/rchak07/Team16/pull/24)

8. Agreed the cache-to-memory ports with Owais and reviewed his main memory before merging it, checked Raunak's core split and dual-core merge, and spotted that `doit.sh` reruns an old build when Verilator fails, so tests could "pass" on stale code, and warned the team.

    Proof: Pull Request [#22](https://github.com/rchak07/Team16/pull/22)

## Design decisions

1. Built the branch logic as its own branch unit instead of adding branch flags to the ALU, with one `BranchTaken` signal for all 6 branches as agreed with Ahsan. The ALU and its 13 tests stayed unchanged and the branch check could move pipeline stage on its own later.

    Proof: Commit [67ca373](https://github.com/rchak07/Team16/commit/67ca373)

2. Kept the data cache write-through with no write-allocate. Memory is always up to date so there are no dirty lines to write back and a store miss doesn't waste a line fetch. The cost was that every store waits for memory. I measured that stores caused most of the remaining slowdown (about 94,000 of 100,000 extra cycles), which the write buffer later cut down.

    Proof: Commit [7535992](https://github.com/rchak07/Team16/commit/7535992)

3. Made the benchmark read wires inside the CPU instead of adding counter hardware. The CPU being measured is the same one being tested and no extra hardware exists only for measuring.

    Proof: Commit [42af742](https://github.com/rchak07/Team16/commit/42af742)

4. Designed the instruction cache to hold its request address during a redirect. My case table included the case where a mispredict changed the PC in the middle of a miss, the cache would otherwise fetch the wrong line. Holding the address means it always finishes the line it started.

    Proof: Commit [13e1509](https://github.com/rchak07/Team16/commit/13e1509)

5. Put the instruction cache and L2 behind switches that are off by default. With every switch off, all tests and benchmark numbers match the agreed baseline, so other people's results stay the same when my features are off, and each one can be measured off against on.

    Proof: Commit [b3a8417](https://github.com/rchak07/Team16/commit/b3a8417)

## Mistakes and fixes

1. For the signed branches, the branch unit first used `$signed(RD1 < RD2)`. That converts the answer of the compare, not the two values going in, so `blt` and `bge` would have compared the values as unsigned. Before I ran it, I changed it to `$signed(RD1) < $signed(RD2)`. The tests now compare `0xFFFFFFFF` with 1, where signed and unsigned give different answers.

    Proof: Commit [67ca373](https://github.com/rchak07/Team16/commit/67ca373)

2. When I added LRU replacement to the data cache, it first wrote 1 to the set's LRU bit on every hit, whichever way was used. The bit has to point at the way used least recently, so after a hit in way 1 the way just used would have been the next one replaced. Before I ran it, I fixed it to `lru[index] <= hit0`, then added a test that the older way is the one replaced.

    Proof: Commit [c5f6096](https://github.com/rchak07/Team16/commit/c5f6096)

3. My dashboard and benchmark read wires inside the CPU by name and builds started failing with "not found" errors, first on my laptop (`StallE`), then whenever the write buffer or L2 was switched on (`MemBusyM`, `WriteDone`). By listing the names Verilator kept, I found that it merges wires that always carry the same value and keeps only one name, and which name survives depends on the Verilator version and the switches. I first switched to a name that existed, then kept the wires for good by marking them in `top.sv` for the L2 and adding a config file that lists them for the dashboard, so the dashboard fix didn't touch the CPU design at all.

    Proof: Commits [e03e92f](https://github.com/rchak07/Team16/commit/e03e92f), [ecf936d](https://github.com/rchak07/Team16/commit/ecf936d), [b3a8417](https://github.com/rchak07/Team16/commit/b3a8417)

## What I learned

1. I learned that a test is only worth something if it can fail. Early on I wrote a register file test that checked the value I had put in rather than what came out, so it would have passed whatever the design did. From then on, my tests checked outputs, and in my stage register tests every input got a different value so swapped wires would show up. I also checked my tests for my teammates' parts by breaking their designs on purpose to make sure the tests failed.

    Proof: Pull Request [#24](https://github.com/rchak07/Team16/pull/24)

2. I learned that a feature only helps if the program uses what it speeds up. With the write buffer on (at memory latency 12, with the prefetcher and L2 also on), the original pdf program took 218,093 cycles and beat the version using our custom `binc` instruction at 308,339, because `binc`'s stores skip the write buffer. On Gaussian at the default settings, the write buffer cut 29% of the cycles, while the instruction cache, L2 and gshare each changed it by less than 0.1%.

    Proof: Commits [18fa7a0](https://github.com/rchak07/Team16/commit/18fa7a0), [317d625](https://github.com/rchak07/Team16/commit/317d625) (`./demo.sh WBUF_EN` gives the 29%)

3. I learned that a performance number only means something if you know what it was measured over. With the write buffer on, the dashboard showed a CPI of 1.46 partway through the run but 1.31 at the end. I worked out that the difference came from the averaging: the dashboard averages over the whole run, so once the faster CPU had finished the pdf, the display loop pulled the average down.

    Proof: Commit [7f653a4](https://github.com/rchak07/Team16/commit/7f653a4)

## What I'd do differently

1. Write-through kept the data cache simple to build and test, but my Phase 2 numbers showed that stores caused most of the slowdown. Knowing that, I would investigate adding a store buffer or making the cache write-back in the same phase, rather than leaving it for the write buffer in Phase 3.

2. I would stop the dashboard counting once the pdf is built, the same point the PDF testbench uses to start plotting. The CPI on the display would then be for building the pdf only, not pulled down by the display loop afterwards.

3. I would agree one Verilator version for the whole team on day one, and build every testbench with each switch on, not just the default. Both the version and the switches change which wire names survive, and catching that early would have saved time at the end.

## Use of AI

I used Claude throughout the project to help with learning, code review, implementation, testing and documentation. My full declaration is in the [team AI declaration](../ai-declaration/README.md). In short:

1. **Documentation.** Claude drafted this statement and my README section from my notes, and suggested wording for some of my commit messages. I chose what went in, rewrote parts and checked every claim against my commits.

2. **Modules and tests.** I wrote the ALU, register file, branch unit and data cache. Claude reviewed them, which is how the two errors in Mistakes and fixes were caught. Claude built the instruction cache and L2 from my design, mostly from my data cache code, plus the slow instruction memory and starting code for the instruction cache's wiring and stall logic. I designed and fully specified every test. Claude turned my specifications into code for some of them, listed in the team declaration, and I wrote the rest. Claude also tweaked my drafts of the `binc` benchmark file, `demo.sh` and the dashboard's `.vlt` file to be syntactically correct.