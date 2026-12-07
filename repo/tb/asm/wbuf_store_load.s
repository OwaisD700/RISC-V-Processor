.text
.globl main
main:
    li t0, 0x200            # t0 = 0x200, a line the cache hasn't seen yet
    li t1, 0x0000002A       # t1 = 42
    sw t1, 0(t0)            # store to a line not in the cache (no-write-allocate)
    lw a0, 0(t0)            # load straight after: misses so it must still see the 42
    bne a0, zero, finish

finish:     # expected result is 42
    bne a0, zero, finish    # loop forever