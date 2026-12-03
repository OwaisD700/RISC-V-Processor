# Instruction cache case table

Read-only, 2 ways, 16-byte lines, INDEX_BITS = 6 (same as the data cache)
Instruction memory before each test:

| Address | Word |
|---|---|
| 0xBFC00000 | 0x11111111 |
| 0xBFC00004 | 0x22222222 |
| 0xBFC00010 | 0x33333333 (next line) |
| 0xBFC00400 | 0x44444444 (same index as 0xBFC00000, different tag) |
| 0xBFC00800 | 0x55555555 (same index again, third tag) |

| # | Case | Do | Expect |
|---|---|---|---|
| 1 | Reset empties the cache | reset, PC = 0xBFC00000 | ReadReq = 1, ICacheBusyF = 1 |
| 2 | Miss asks for the line start | PC = 0xBFC0000C | ReadAddr = 0xBFC00000 |
| 3 | Miss then fill, LATENCY 0 | PC = 0xBFC00000 | busy 1 cycle, then InstrF = 0x11111111 |
| 4 | Miss then fill, LATENCY 6 | PC = 0xBFC00000 | busy 7 cycles, then InstrF = 0x11111111 |
| 5 | Same line hits | after 3, PC = 0xBFC00004 | no miss, InstrF = 0x22222222 the same cycle |
| 6 | Next line misses | after 3, PC = 0xBFC00010 | ReadReq = 1, ReadAddr = 0xBFC00010 |
| 7 | Both ways | PC = 0xBFC00000 then 0xBFC00400 | first fills way 0, second fills way 1, then both hit |
| 8 | LRU replaces the older way | 0xBFC00000, 0xBFC00400, 0xBFC00000 again, then 0xBFC00800 | 0xBFC00800 replaces 0xBFC00400, so 0xBFC00000 still hits and 0xBFC00400 misses |
| 9 | Sequential fetch | PC = 0xBFC00000, 04, 08, 0C | 1 miss, then 3 hits |
| 10 | ICacheMiss counts misses | case 9 | ICacheMiss high for 1 cycle in total |
| 11 | PC changes during a miss (redirect) | LATENCY 6: PC = 0xBFC00000, after 2 cycles PC = 0xBFC00400 | ReadAddr stays 0xBFC00000 until ReadDone (M1); then a new miss for 0xBFC00400; ends with InstrF = 0x44444444 |
| 12 | Hit doesn't stall | after 3, PC = 0xBFC00000 | ICacheBusyF = 0 |
| 13 | Switch off (ICACHE_EN = 0) | all CPU tests and the benchmark | same results as without the I-cache (the predictor row in the phase 2 table: 772 / 256309 / 651451 cycles) |
| 14 | Switch on (ICACHE_EN = 1, LATENCY 6) | all CPU tests | all pass |