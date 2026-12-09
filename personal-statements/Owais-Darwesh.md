# Personal statement: Owais Darwesh

Team 16 - GitHub: OwaisD700

## Introduction

Our team built a RISC-V (RV32I) processor in SystemVerilog. We started with a single-cycle CPU, developed it into a five-stage pipeline with a data cache and branch prediction, and later extended it with features such as an instruction cache, an L2 cache, a write buffer and dual-core support.

I planned and coordinated the project: I wrote the plan for each phase, assigned the work and organised the meetings. In Phase 1 my package was D: the data memory and integrating the single-cycle CPU. In Phases 2 and 3 my package was C: main memory, the refill controller, the `pc_top` rework, branch prediction, the dual-core arbiter and the prefetcher, plus the tests for package A.

## What I contributed

1. Planned and coordinated the project across all three phases. Each plan split the processor into four packages, assigned them to members, listed the interfaces between packages and set dated gates, with a diagram for every package. I organised the meetings at three points in each phase:
    - at the start, so everyone had the same picture of the plan;
    - midway, when others needed someone's work in place to build on;
    - at the end, to decide what could merge to `main` and what still needed testing.

    When a teammate fell behind, I checked in with them and moved the work to someone else or took it on myself (item 2). I replanned when the scope changed: dual-issue superscalar was dropped on 30 Nov, and the lecturer ruled out interrupts on 2 Dec. I also set up CODEOWNERS and a diagram change-request template, and merged teammates' pull requests during integration.

    Proof: Commits [c36ef63](https://github.com/rchak07/Team16/commit/c36ef63), [37c85de](https://github.com/rchak07/Team16/commit/37c85de), [37c58e4](https://github.com/rchak07/Team16/commit/37c58e4), [88203f2](https://github.com/rchak07/Team16/commit/88203f2); Pull Requests [#11](https://github.com/rchak07/Team16/pull/11), [#21](https://github.com/rchak07/Team16/pull/21), and merges of [#18](https://github.com/rchak07/Team16/pull/18), [#23](https://github.com/rchak07/Team16/pull/23), [#33](https://github.com/rchak07/Team16/pull/33)

2. For the Lab 4 CPU my role was verification. I wrote the ALU and register file unit tests with a test plan, and recorded the top-level evidence (`verify.cpp` passing, waveforms). When the sign extension and control unit fell behind, I wrote those too: the sign extension block and the control unit for `addi` and `bne`. I then made both work with `top`.

    Proof: Commits [9856f9b](https://github.com/rchak07/Team16/commit/9856f9b), [fce6d87](https://github.com/rchak07/Team16/commit/fce6d87), [0672f26](https://github.com/rchak07/Team16/commit/0672f26) (verification), [ddad13c](https://github.com/rchak07/Team16/commit/ddad13c), [5d13a38](https://github.com/rchak07/Team16/commit/5d13a38), [fb8aa1b](https://github.com/rchak07/Team16/commit/fb8aa1b) (taken on); Pull Requests [#3](https://github.com/rchak07/Team16/pull/3), [#9](https://github.com/rchak07/Team16/pull/9) from the `verification` branch

3. In Phase 1, wrote the data memory (byte, halfword and word access), integrated packages A, B and C into the single-cycle `top.sv` and tested package C's PC and instruction memory.

    Proof: Commits [05ced69](https://github.com/rchak07/Team16/commit/05ced69), [0442afc](https://github.com/rchak07/Team16/commit/0442afc), [b8b4c4f](https://github.com/rchak07/Team16/commit/b8b4c4f), [ead2414](https://github.com/rchak07/Team16/commit/ead2414); Pull Requests [#17](https://github.com/rchak07/Team16/pull/17), [#19](https://github.com/rchak07/Team16/pull/19)

4. Wrote the memory side of the pipeline:
    - the slow main memory (`main_mem`, with a `LATENCY` parameter, 128-bit line reads and word writes);
    - the refill controller between the data cache and memory;
    - the `pc_top` rework, which added a fetch enable and a three-way next-PC choice (redirect, predicted or sequential).

    Proof: Commits [f09519a](https://github.com/rchak07/Team16/commit/f09519a), [a7ae752](https://github.com/rchak07/Team16/commit/a7ae752), [97a2114](https://github.com/rchak07/Team16/commit/97a2114), [812b33e](https://github.com/rchak07/Team16/commit/812b33e); Pull Requests [#22](https://github.com/rchak07/Team16/pull/22), [#25](https://github.com/rchak07/Team16/pull/25), [#31](https://github.com/rchak07/Team16/pull/31)

5. Wrote the branch predictor: a 16-entry branch target buffer with 2-bit counters that predicts in fetch. It cut `1_addi_bne` from 1,278 to 772 cycles (the single-cycle CPU takes 766). On Gaussian it cut 288,041 cycles to 256,309, 11% fewer.

    Proof: Commits [301e54b](https://github.com/rchak07/Team16/commit/301e54b), [058b8de](https://github.com/rchak07/Team16/commit/058b8de); Pull Request [#41](https://github.com/rchak07/Team16/pull/41)

6. Wrote the arbiter that lets two cores share one memory port. It is a round-robin state machine with a `Lock` input that holds the grant on one core for a whole `amoadd.w`.

    Proof: Commits [881cd09](https://github.com/rchak07/Team16/commit/881cd09), [2675bf4](https://github.com/rchak07/Team16/commit/2675bf4); Pull Request [#53](https://github.com/rchak07/Team16/pull/53)

7. Put the refill controller into the core and built a next-line prefetcher inside it, behind `PREFETCH_EN`. It cut Gaussian by 1.46% and Triangle by 1.49%.

    Proof: Commits [aa85dd8](https://github.com/rchak07/Team16/commit/aa85dd8), [eb87e45](https://github.com/rchak07/Team16/commit/eb87e45), [95bf47b](https://github.com/rchak07/Team16/commit/95bf47b), [c9dcf91](https://github.com/rchak07/Team16/commit/c9dcf91); Pull Request [#63](https://github.com/rchak07/Team16/pull/63)

8. Added a 4-entry return address stack (`RAS_EN`) and a gshare option (`GSHARE_EN`, which uses a 4-bit global history). The return address stack cut mispredictions on both PDF programs from 14 to 12.

    Proof: Commits [348f3c7](https://github.com/rchak07/Team16/commit/348f3c7), [4c51322](https://github.com/rchak07/Team16/commit/4c51322), [bdfff5e](https://github.com/rchak07/Team16/commit/bdfff5e); Pull Requests [#72](https://github.com/rchak07/Team16/pull/72), [#74](https://github.com/rchak07/Team16/pull/74)

9. Tested Ahsan's work: unit tests for the hazard unit (forwarding, load-use, mispredict, memory stall and their priority), and five hazard programs that run through the full pipeline. I also wrote an M-extension test that runs division by zero and `INT_MIN ÷ −1` through the pipeline.

    Proof: Commits [394389e](https://github.com/rchak07/Team16/commit/394389e), [419e738](https://github.com/rchak07/Team16/commit/419e738), [11f37ed](https://github.com/rchak07/Team16/commit/11f37ed), [dd081d7](https://github.com/rchak07/Team16/commit/dd081d7); Pull Requests [#27](https://github.com/rchak07/Team16/pull/27), [#42](https://github.com/rchak07/Team16/pull/42), [#73](https://github.com/rchak07/Team16/pull/73)

## Design decisions

1. I structured the plan so four people could work in parallel:
    - Pairs built the larger blocks (A and B the pipeline, C and D the cache).
    - Each package was tested by someone who hadn't written it (A→D→B→C→A), so tests followed the agreed interface, not the code.
    - In Phase 3 every feature sat behind a parameter that defaults to off. `main` kept passing while features merged, and each feature could be measured off against on.

    Proof: [Phase 2 plan](../docs/plan/phase2/README.md), [Phase 3 plan](../docs/plan/phase3/README.md), Commits [37c58e4](https://github.com/rchak07/Team16/commit/37c58e4), [88203f2](https://github.com/rchak07/Team16/commit/88203f2)

2. I fixed the main memory's interface early and wrote down its handshake rules (M1–M3). Every later memory block used the same ports: the refill controller, arbiter, write buffer and L2. Each could sit in front of `main_mem` without the data cache changing.

    Proof: Commit [73a630e](https://github.com/rchak07/Team16/commit/73a630e), [Phase 2 interfaces, section 5](../docs/plan/phase2/interfaces.md#5-cache--pipeline-d-and-c-used-by-a-and-b)

3. I made the prefetcher a one-line stream buffer in the refill controller instead of writing into the data cache. Ilyas's cache and its tests stayed unchanged, and with `PREFETCH_EN` off the controller just passes requests through.

    Proof: Commits [3e84807](https://github.com/rchak07/Team16/commit/3e84807), [eb87e45](https://github.com/rchak07/Team16/commit/eb87e45), [95bf47b](https://github.com/rchak07/Team16/commit/95bf47b)

## Mistakes and fixes

1. I wrote and merged the refill controller in Phase 2, but it was never instantiated. The cache was wired straight to `main_mem`, and since every test passed, nobody noticed. I found it on 2 Dec while checking the repo for the Phase 3 plan. I first put it into the core as a pass-through and checked the regression still passed, then built the prefetcher inside it.

    Proof: Commits [812b33e](https://github.com/rchak07/Team16/commit/812b33e) (written), [3e84807](https://github.com/rchak07/Team16/commit/3e84807), [aa85dd8](https://github.com/rchak07/Team16/commit/aa85dd8) (put into the core)

2. My first gshare version reset its 2-bit counters to strongly not taken. When I recorded its benchmark row, PDF mispredictions had doubled from 12 to 24. gshare spreads each branch over several counters, one per history pattern, so each counter had to be trained up from strongly not taken. Resetting to weakly taken fixed it.

    Proof: Commits [bdfff5e](https://github.com/rchak07/Team16/commit/bdfff5e) (first version and its benchmark row), [3de249b](https://github.com/rchak07/Team16/commit/3de249b) (fix); Pull Request [#75](https://github.com/rchak07/Team16/pull/75)

## What I learned

1. When someone falls behind, it is better to move the work early than to rescue it late. In Lab 4 I took on the sign extension and control unit while there was still time to build and test them, before they blocked the CPU. After that I checked in between meetings, so slips showed up while work could still be moved.

    Proof: Commits [ddad13c](https://github.com/rchak07/Team16/commit/ddad13c), [5d13a38](https://github.com/rchak07/Team16/commit/5d13a38)

2. Agreeing interfaces before anyone writes code is what lets a team work in parallel. The Phase 2 interfaces let the pipeline and the cache be built separately and joined. In Phase 3 four memory blocks went in front of `main_mem` without the cache changing.

    Proof: [Phase 2 interfaces](../docs/plan/phase2/interfaces.md), [Phase 3 interfaces](../docs/plan/phase3/interfaces.md)

3. How much a feature helps depends on the program. The predictor cut cycles by 11–40% because every program is built from loops. The prefetcher saved about 1.5% and gshare nothing, because these programs have few branches that depend on earlier ones.

    Proof: [Phase 3 benchmark table](../docs/plan/phase3/README.md#evidence-we-will-show)

4. Hardware blocks running at different speeds coordinate through handshakes. I built the arbiter without knowing what an arbiter did, and learned three things from it. A request must be held until its done signal arrives. Round-robin stops either core starving the other. A read-modify-write needs a lock, so the other core can't slip in between the read and the write.

    Proof: Commits [881cd09](https://github.com/rchak07/Team16/commit/881cd09), [2675bf4](https://github.com/rchak07/Team16/commit/2675bf4)

## What I'd do differently

1. Write each feature's README when it is merged, as part of the pull request checklist: what it does, its switch and its measured result. The final README would then be a matter of collecting sections, instead of working out afterwards who did what.

2. Update the plan documents in the same pull request as the RTL. By the end, the Phase 3 `interfaces.md` listed a `PrefetchHit` wire that doesn't exist and missed the predictor's `StallF` and `UpdateBranch` inputs.

3. Wire every new block into the CPU as soon as it compiles, even as a pass-through, so nothing sits outside the processor for a whole phase as the refill controller did.

4. Write a benchmark for each feature that exercises what it speeds up, so their gains can be shown, not just their correctness. That means deep call chains for the return address stack, correlated branches for gshare and long sequential loads for the prefetcher.

## Reflection

What I enjoyed most was the RTL: learning about a new piece of hardware, then understanding why it is useful by building it. My favourite was the prefetcher. The idea is simple: when the cache misses on one line, fetch the next one too, because the program will probably want it soon. Once I saw how that saved cycles, with the next miss served from the buffer instead of waiting the full memory latency, the design made complete sense.

I will take away what it takes to organise a team: planning ahead, keeping everyone on the same page and acting early when work slips. Given the dynamics of the team, I think I did a good job of it. I will also take away how to design RTL, from the memory side to branch prediction.
