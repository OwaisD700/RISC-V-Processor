# both cores add 1 to a shared counter 100 times with amoadd.w
# core 0 waits for both to finish then loads the counter into a0
main:
    li      t0, 0x80        # counter which is in the uncached window
    li      t1, 0x84        # how many cores have finished
    li      t2, 1
    li      t3, 100
loop:
    amoadd.w zero, t2, (t0)
    addi    t3, t3, -1
    bne     t3, zero, loop
    amoadd.w zero, t2, (t1)
    bne     tp, zero, idle  # core 1 stops here
    li      t5, 2
wait:
    lw      t4, 0(t1)
    bne     t4, t5, wait
    lw      a0, 0(t0)       # should be 200
idle:
    j       idle
