# RTL file authors

Who wrote each module or file in this folder, by team member.

### A · Ahsan Chaudhary

<br><br><br>

### B · Raunak Chakraborty

<br><br><br>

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
