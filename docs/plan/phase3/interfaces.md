# Phase 3 interfaces: dual-core, M extension, custom instruction, memory path, predictor

Status: **draft v0 for the Thu 3 Dec checkpoint**. Becomes **v1** when agreed.
Only signals that **cross a package boundary** are listed. How a module works inside is up to its owner.
Everything in [phase2/interfaces.md](../phase2/interfaces.md) still holds unless a section below changes it. Names follow its [section 8](../phase2/interfaces.md#8-naming): Harris & Harris names with a stage suffix `F D E M W`.
Status column: **keep** = unchanged · **changed** = renamed or widened · **new** = does not exist yet.

---

## 1. The memory link (everyone)

Every memory block uses the `main_mem` ports and the handshake **M1–M3** from [phase2/interfaces.md section 5](../phase2/interfaces.md#5-cache--pipeline-d-and-c-used-by-a-and-b), unchanged:
`ReadReq`, `ReadAddr`[32], `ReadDone`, `ReadLine`[128], `WriteReq`, `WriteAddr`[32], `WriteData`[32], `WriteFunct3`[3], `WriteDone`.

Each block **looks like `main_mem` to the block above it and like the cache to the block below it**, so any block can be switched off by wiring straight through.

| Order (top → bottom) | Block | Owner | Above it | Below it |
|---|---|---|---|---|
| 1 | L1 data cache (`data_cache.sv`) | D | pipeline MEM stage | prefetcher |
| 2 | prefetcher (`refill_controller.sv`) | C | L1 | write buffer |
| 3 | write buffer | B | prefetcher | core port |
| 4 | arbiter | C | two core ports | L2 |
| 5 | L2 (`data_cache.sv`, bigger) | D | arbiter | `main_mem` |
| 6 | `main_mem` | C | L2 | none |

**New rule M4 (Lock, B + C).** A core raises `Lock` on its port before the read of an `amoadd.w` and lowers it after that instruction's `WriteDone`. While `Lock` is high the arbiter does not grant the other core. `Lock` is ignored by every block except the arbiter; blocks between the core and the arbiter pass it through unchanged. The `amoadd.w` write is never held in the write buffer: once the buffer is empty it passes it straight through, so the `WriteDone` that lowers `Lock` is memory's own.

**Read-only link (D).** The instruction cache and `instr_mem` use only the read half: `ReadReq`, `ReadAddr`, `ReadDone`, `ReadLine`, with M1 and M2.

## 2. `core.sv` and `top.sv` (B)

**`top`**: ports **keep** (`clk`, `rst`, `trigger`, `a0`). `a0` is core 0's `a0`. Parameters: `N_CORES` (1 or 2, default 1) and the switches in section 10.

**`core`** (**new**): today's `top.sv` minus `main_mem`.

| Port | Dir | Width | Notes |
|---|---|---|---|
| `clk`, `rst`, `trigger` | in | 1 | as `top` |
| `a0` | out | 32 | `x10`, as today |
| memory link | | | the section 1 ports, `core` on the cache side |
| `Lock` | out | 1 | M4 |

Parameter `HART_ID` (0 or 1). `regfile` resets `x4` (`tp`) to `HART_ID`; every other register resets to 0 as today.

**Instance names** are fixed in the split PR because `top-benchmark_tb.cpp` reads wires through them (`top__DOT__MemReadM` becomes a path through the core instance). B updates the paths in the harness in the same PR.

## 3. Arbiter (C, used by B)

| Port | Dir | Width | Notes |
|---|---|---|---|
| `clk`, `rst` | in | 1 | |
| core 0 link + `Lock0` | | | section 1 ports with suffix `0`: `ReadReq0`, `ReadAddr0`, … , `WriteDone0` |
| core 1 link + `Lock1` | | | same with suffix `1` |
| lower link | | | section 1 ports, no suffix, towards L2 / `main_mem` |

- One request at a time goes down (M3). A granted core keeps the grant from its request to its `Done` (M1), and for as long as its `Lock` is high (M4).
- Tie: round robin, the core not served last wins.
- With `N_CORES = 1` the arbiter is not instantiated; core 0 connects straight to the lower link.

## 4. Decoder and new control signals (A, used by B)

`control_unit` (A) gets these new outputs. Each is carried through ID/EX and EX/MEM like `MemReadE` (section 1 of the Phase 2 file), and is 0 in a bubble.

| Signal | Status | Width | Meaning |
|---|---|---|---|
| `MulDivD` | new | 1 | instruction goes to the mul / div unit (opcode `0110011`, funct7 `0000001`) |
| `AmoD` | new | 1 | `amoadd.w` (opcode `0101111`, funct3 `010`, funct5 `00000`) |
| `BincD` | new | 1 | `binc` (opcode `0001011`, funct3 `000`, funct7 `0000000`) |
| `MemReadD`, `MemWriteD` | keep | 1 | both 1 for `amoadd.w` and `binc` |
| `ResultSrcD` | keep | 2 | `RESULT_MEM` for `amoadd.w` and `binc` (rd is written from memory, like a load) |

The decoder receives the full seven-bit `funct7` field (`InstrD[31:25]`) alongside the existing `funct7b5` input. It recognises M instructions only when `M_EN=1` and the full field equals `0000001`. The existing `funct3E` selects the operation. With `M_EN=0`, M instructions have no register or memory side effects. AMOADD.W matches `funct7[6:2]=00000` with either value of each ordering bit (`aq`, `rl`).

## 5. Mul / div unit (A)

| Port | Dir | Width | Notes |
|---|---|---|---|
| `clk`, `rst` | in | 1 | |
| `MulDivE` | in | 1 | selected instruction in EX, gated low while an older MEM request is busy |
| `funct3E` | in | 3 | which of the 8 instructions |
| `SrcAE`, `SrcBE` | in | 32 | the forwarded operands |
| `MulDivResultE` | out | 32 | |
| `DivBusyE` | out | 1 | high while a divide is running (section 7) |

**Into the datapath (A, reviewed by B):** `ALUOutE = MulDivE ? MulDivResultE : ALUResultE` feeds the `ExecResult` mux where `ALUResultE` does today. Results follow the spec, with no traps: `x ÷ 0` gives quotient −1 and remainder `x`; `INT_MIN ÷ −1` gives `INT_MIN` and 0.

Multiplication completes in EX. Division latches both operands on acceptance and processes one dividend bit per clock for 32 iterations. A zero divisor goes directly to the result state. The existing forwarding paths consume the result on the first cycle `DivBusyE` is low.

## 6. RMW sequencer and the uncached window (A + B)

The MEM-stage sequencer sits between the pipeline and L1. With `BINC_EN=1`, it accepts an unsigned-byte read, increments the byte modulo 256 and issues one byte store to the same address. Writeback uses the new byte, zero-extended to 32 bits. Each transaction waits for the cache to accept it. `BINC_EN=0` leaves the encoding inert. B owns the uncached memory path and atomic integration.

| Port | Dir | Width | Notes |
|---|---|---|---|
| `AmoM`, `BincM` | in | 1 | section 4 |
| `ExecResultM` | in | 32 | address (`rs1 + rs2` for `binc`, `rs1` for `amoadd.w`) |
| `WriteDataM` | in | 32 | `rs2`, the amount for `amoadd.w` |
| `WbufEmpty` | in | 1 | from the write buffer; `amoadd.w` waits for it (so a flag never overtakes older stores) |
| `RmwBusyM` | out | 1 | high from the read until the write is accepted (section 7) |
| `RmwResultM` | out | 32 | `binc`: the new count (byte, zero-extended). `amoadd.w`: the old word. Goes into `ReadDataM` |
| `Lock` | out | 1 | M4, for `amoadd.w` only |

The atomic decoder carries `AmoD` through `AmoE` to `AmoM`. In MEM, `ExecResultM` holds the forwarded `rs1` address and `WriteDataM` holds the forwarded `rs2` addend. While `AmoM` or `BincM` is active, the RMW sequencer drives the cache (the core's cache request, address, data and funct3 come from it, not from ordinary load/store signals), and `rd` is written with `RmwResultM`.

**Uncached window (B, reviewed by D):** addresses `0x000`–`0x0FF`. `data_cache` has a parameter `UNCACHED_WINDOW` (default 0). When 1, a load with `A < 32'h100` always goes to memory and never fills the cache, and a store goes through as today (write-through, no write-allocate). `core` takes `UNCACHED_EN` and passes it on; `top` sets it to `N_CORES == 2`, so a single-core build is unchanged. `amoadd.w` is only used inside this window.

## 7. `hazard_unit` (A)

| Input | Status | From | Stalls | Also |
|---|---|---|---|---|
| `MemBusyM` | keep | L1 | F D E M | `FlushW`, as today |
| `ICacheBusyF` | new | instruction cache (D) | F | `FlushD`, so no instruction enters ID while fetch waits |
| `DivBusyE` | new | mul / div unit (A) | F D E | `FlushM` (a bubble into MEM) |
| `RmwBusyM` | new | RMW sequencer (A + B) | F D E M | `FlushW`, like `MemBusyM` |

The cache wait and the read-modify-write wait both hold EX/MEM, flush WB and defer divider issue. An active `binc` keeps its MEM-stage operands across both the read and write. A divide holds IF through EX and clears EX/MEM with `FlushM` once MEM is free, so older instructions can drain. EX retains its forwarded operands across either stall. With both waits clear, a redirect has priority over a load-use interlock and an instruction-cache miss.

## 8. Predictor (C, used by A and B)

`branch_predictor` keeps every Phase 2 port and adds:

| Port | Dir | Width | Status | Notes |
|---|---|---|---|---|
| `InstrF` | in | 32 | new | so the RAS can spot a call or a `ret` in fetch |
| `UpdateBranch` | in | 1 | new | `BranchE`, so gshare's history only shifts on branches, not on `jal` |

- **Call** = `jal` or `jalr` with `rd = x1`: push `PCF + 4`. **Ret** = `jalr x0, 0(x1)`: pop, `PredTakenF = 1`, `PredTargetF` = the popped address. 4 entries; overflow overwrites the oldest.
- `redirect_unit` (keep) already checks `TargetE != PredTargetE`, so a wrong `ret` prediction redirects as today. **D7 changes:** `jalr` is now predicted, but only for `ret`, and only by the RAS. It still never trains the BTB.
- **gshare:** 4-bit global history `GHR`, shifts in `UpdateTaken` when `UpdateEn && UpdateBranch`. Counter index `= PCF[5:2] ^ GHR`. BTB tags and targets do not change.

## 9. Write buffer (B) and prefetcher (C)

**Write buffer:** `WBUF_DEPTH` entries (default 4) of `{WriteAddr, WriteData, WriteFunct3}`. A store goes in and the L1 sees `WriteDone` the next cycle. Entries drain in order, one `WriteReq` at a time. A load miss below the L1 waits until the buffer is empty. Full buffer → the L1 holds `MemBusyM`. Exposes `WbufEmpty` (section 6) and `WbufFull` (dashboard). The read request to the lower link is `ReadReq = (prefetcher read request) && WbufEmpty`, so a prefetch read also waits for the buffer to empty. For `binc` and `amoadd.w`, the buffer is bypassed when it is empty (`Bypass = RmwActiveM && WbufEmpty`); until then it drains normally. `WBUF_DEPTH` is fixed at 4 (pointer widths are hard-coded for now).

**Prefetcher:** one-line stream buffer (tag + 16 bytes) inside `refill_controller.sv`.

| Event | Does |
|---|---|
| load miss on line N, buffer holds N | `ReadDone` to the L1 next cycle with the buffered line, then fetch N+1 |
| load miss on line N, buffer misses | fetch N for the L1 as today, then N+1 into the buffer |
| miss while a prefetch is in flight | wait for its `Done` (M1), then serve the miss |
| store to the buffered line | drop the buffer |

Exposes `PrefetchHit` (dashboard).

## 10. Switches (top-level parameters)

Every switch defaults to **0** (off), except `N_CORES = 1`. All off = today's `main`. The demo script sets them with Verilator `-G`.

| Parameter | Owner | Turns on |
|---|---|---|
| `N_CORES` (1, 2) | B | second core and the arbiter |
| `WBUF_EN` | B | write buffer |
| `PREFETCH_EN` | C | stream buffer |
| `RAS_EN`, `GSHARE_EN` | C | RAS, gshare |
| `ICACHE_EN` | D | instruction cache; `instr_mem` gets `LATENCY` |
| `L2_EN` | D | L2 (16 KB, `L2_LATENCY` default 2) |
| `M_EN` | A | M extension decode (off: those encodings stay illegal) |
| `BINC_EN` | A | `binc` decode |

*`UNCACHED_EN` and `HART_ID` are per-core parameters set by top; they are not top level switches*

## 11. Dashboard and benchmark signals (D reads, owners expose)

The testbench reads these wires inside `core` (as `top-benchmark_tb.cpp` does today). Names are fixed here so D does not wait.

| Wire | Status | Owner | Counts |
|---|---|---|---|
| `MemReadM`, `ReadReq`, `ReadDone`, `WriteDone` | keep | — | loads, misses, stores (already read) |
| `MispredictE` | keep | A | mispredicts |
| `StallF` | keep | A | stall cycles |
| `PrefetchHit` | new | C | misses served from the stream buffer |
| `WbufFull` | new | B | cycles stalled on a full buffer |
| `ICacheMiss` | new | D | instruction misses |
| `L2Hit` | new | D | L2 hits |

## 12. Naming additions

| Layer | Rule | Example |
|---|---|---|
| New per-core signals | stage suffix, as Phase 2 | `MulDivE`, `AmoM`, `RmwBusyM`, `ICacheBusyF` |
| Arbiter ports | the section 1 name plus the core number | `ReadReq0`, `WriteDone1`, `Lock0` |
| Switches | upper case, `_EN` for on / off | `PREFETCH_EN`, `N_CORES` |

**New files:** `core.sv`, `arbiter.sv`, `mul_div.sv`, `rmw_unit.sv`, `write_buffer.sv`, `instr_cache.sv` (or a second `data_cache` instance; D decides). Tests follow the Phase 2 rule: `<module>_tb.cpp`, whole-CPU tests `top-<name>_tb.cpp`.
