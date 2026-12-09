# RTL file authors

Who wrote each module or file in this folder, by team member.

### A · Ahsan Chaudhary

<br><br><br>

### B · Raunak Chakraborty

| File | Contribution |
| --- | --- |
| [`write_buffer.sv`](write_buffer.sv) | Sole author. 4-entry FIFO write buffer with early store acknowledge and a bypass for `amoadd.w` (`WBUF_EN`) |
| [`instr_mem.sv`](instr_mem.sv) | Sole author. Phase 1 instruction memory: 4 KB at `0xBFC00000`, byte-addressed, loads `program.hex` |
| [`if_id.sv`](if_id.sv), [`id_ex.sv`](id_ex.sv), [`ex_mem.sv`](ex_mem.sv), [`mem_wb.sv`](mem_wb.sv) | Sole author. Pipeline stage registers, with enable and flush where each stage needs them |
| [`pc_top.sv`](pc_top.sv), [`mux4.sv`](mux4.sv) | Original author. PC register with reset and a 4-input next-PC mux (reworked by Owais for the pipeline) |
| [`core.sv`](core.sv), [`top.sv`](top.sv) | Pipelined top with all five stages and the hazard and redirect units, then the core/top split, the dual-core build (`N_CORES`), `amoadd.w` routing and the write buffer wiring (`WBUF_EN`) |
| [`regfile.sv`](regfile.sv) | Write bypass for a same-cycle read after write, and `x4` reset to `HART_ID` (original by Ilyas) |
| [`data_cache.sv`](data_cache.sv) | Added the uncached window for shared flags, `UNCACHED_WINDOW` (original by Ilyas) |


### C · Owais Darwesh

| File | Contribution |
| --- | --- |
| [`main_mem.sv`](main_mem.sv) | Sole author. Slow main memory with a `LATENCY` parameter, 128-bit line reads and word writes |
| [`refill_controller.sv`](refill_controller.sv) | Sole author. Link between the data cache and memory, with the next-line prefetcher (`PREFETCH_EN`) |
| [`branch_predictor.sv`](branch_predictor.sv) | Sole author. 16-entry BTB with 2-bit counters, return address stack (`RAS_EN`) and gshare (`GSHARE_EN`) |
| [`arbiter.sv`](arbiter.sv) | Sole author. Round-robin arbiter that lets two cores share one memory port, with `Lock` for `amoadd.w` |
| [`data_mem.sv`](data_mem.sv) | Sole author. Phase 1 data memory with byte, halfword and word access |
| [`pc_top.sv`](pc_top.sv) | Pipeline rework: fetch enable and three-way next-PC choice (original by Raunak) |
| [`core.sv`](core.sv), [`top.sv`](top.sv) | Wiring for the refill controller, prefetcher, return address stack and gshare switches; Phase 1 integration of `top.sv` |
| [`control_unit.sv`](control_unit.sv), [`sign_ext.sv`](sign_ext.sv) | First versions for the Lab 4 CPU (`addi`, `bne`), later extended by Ahsan |

### D · Ilyas Ourida

<br><br><br>

[Back to the team README](../../README.md#submission-documents)
