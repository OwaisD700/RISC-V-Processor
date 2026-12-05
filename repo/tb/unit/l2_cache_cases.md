# L2 cache case table

16KB, 2 ways, 16-byte lines, INDEX_BITS = 9, L2_LATENCY = 2, write-through, no-write-allocate
Looks like main_mem to the L1 above and like the L1 to main_mem below
Memory before each test:

| Address | Word |
|---|---|
| 0x10000 | 0x12345678 |
| 0x12000 | 0xCAFEF00D (same index as 0x10000, different tag) |
| 0x14000 | 0x0BADF00D (same index again, third tag) |

| # | Case | Do | Expect |
|---|---|---|---|
| 1 | Reset empties the cache | reset, read 0x10000 | MainReadReq = 1, MainReadAddr = 0x10000 |
| 2 | Read miss goes to main_mem | read 0x10000 | line passed up with main_mem's ReadDone |
| 3 | Read miss, LATENCY 6 | read 0x10000 | waits 6 cycles |
| 4 | Read hit | read 0x10000 twice | second read: main_mem not asked, ReadDone after 2 cycles |
| 5 | LATENCY 12 | read 0x10000 twice | miss waits 12 cycles, hit still 2 |
| 6 | Both ways | read 0x10000 then 0x12000 | both stay, main_mem read twice in total |
| 7 | LRU replaces the older way | 0x10000, 0x12000, 0x10000, then 0x14000 | 0x12000 replaced, 0x10000 kept |
| 8 | Write-through | sw 0xDEADBEEF to 0x10000 | reaches main_mem, waits for its WriteDone (6 cycles) |
| 9 | Write hit updates the L2 copy | read 0x10000, sw 0xDEADBEEF, read again | 0xDEADBEEF, still a hit |
| 10 | Write miss doesn't allocate | sb to 0x10000, then read | the read still misses |
| 11 | L2Hit counts read hits only | miss, hit, write, hit | L2Hit high for 2 cycles in total |
| 12 | Switch off (L2_EN = 0) | all CPU tests and the benchmark | same as without the L2 (772 / 256309 / 651451 cycles) |
| 13 | Switch on (L2_EN = 1), LATENCY 6 and 12 | all CPU tests | all pass, same a0 |