# Team AI declaration

Each member declares below how they used AI tools in this project and where.

### A · Ahsan Chaudhary

<br><br><br>

### B · Raunak Chakraborty

| Area | How AI was used |
| --- | --- |
| RTL | I used AI to help with the thinking of how I could build certain modules towards the latter stages of the project, when we were onto the extension tasks. In particular, within the `write-buffer` module, used to temporarily store the stores from cache into memory to speed up the processor, I used AI to think about how I could implement a fixed size FIFO data structure using pointers, which I eventually implemented. |
| Tests | As I was testing other people's modules, I used AI to gain a quick high-level understanding of what they were trying to achieve before I started writing the testbench. After testing, I used AI to confirm whether I had exhaustively covered all the possible test cases. Had I missed something out, I immediately added the relevant test case and retested. |
| Documentation | I mainly used AI to assist me with the formatting and also to double check that I hadn't left anything out when I was writing my statements. I also used it to keep track of all the aspects of the project I had worked on, to make it easier for me to write the statements when the time came. |

### C · Owais Darwesh

| Area | How AI was used |
| --- | --- |
| RTL | I wrote my RTL myself: `main_mem`, `refill_controller`, the `pc_top` rework, `branch_predictor` (BTB, return address stack, gshare), `arbiter` and the prefetcher. When I was stuck, AI gave small hints and guidance, usually a question pointing at the part to look at, and checked my code by linting and compiling it. It did not write the modules. |
| Tests | AI wrote the skeleton of a test, and I filled in the gaps: the test cases and the checks. Doing this made sure I understood what each test was checking. |
| Planning | The plan, the focus of each phase and the split of work between members were my own. AI helped me communicate the plan to my teammates by drawing the diagrams and writing up the interface documents from my decisions, so every member could easily understand it. |
| Documentation | AI drafted my README section and personal statement from my answers and the commit history. I decided what to include, corrected the drafts and reviewed the final text. |

### D · Ilyas Ourida

I used Claude throughout the project to help with learning, code review, implementation, testing and documentation.

| Area | What I did | How Claude helped |
| --- | --- | --- |
| Learning | Applied these concepts when developing the processor | Explaining concepts such as caches, pipelining and Verilator and helping me understand the lab files |
| ALU, register file, branch unit, data cache | Wrote the RTL, made corrections and tested the implementations | Reviewing my implementations, identifying potential errors and explaining corrections |
| Instruction cache and L2 cache | Planned both from my data cache, wrote their case tables (which included a redirect during a miss that could fetch the wrong line, so the instruction cache holds its request address), decided how the instruction cache stalls, wired the L2 in, fixed its reset style, and tested both with each switch on and off | Built `instr_cache.sv` and `l2_cache.sv` from my design, mostly from my data cache code, plus `instr_mem_slow.sv` and starting code for the instruction cache's wiring and stall logic |
| Tests | Designed and fully specified every test, wrote the other tests, and checked tests by breaking the designs on purpose, some with Claude's help | Turned my comprehensive test specifications into test code for the remaining tests: the other 18 per-instruction tests, data cache tests 6 to 14, three of the four stage register tests, the instruction cache, L2 and write buffer tests, and a draft of the two-core counter test |
| Scripts and config | Drafted the scripts, integrated them, ran the benchmarks and collected the measurements | Tweaked my drafts of the `binc` benchmark file, `demo.sh` and the dashboard's `.vlt` file to be syntactically correct |
| Documentation | Chose what went into my statement and README, rewrote parts and checked every claim against my commits | Drafted my personal statement and README section from my notes, and suggested wording for some of my commit messages |

[Back to the team README](../README.md#submission-documents)
