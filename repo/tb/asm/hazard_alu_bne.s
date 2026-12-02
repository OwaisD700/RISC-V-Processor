.text
.globl main
main:
    li t1, 5                # t1 starts as 5
    li t0, 3
    addi t1, t0, -3         # t1 = 0
    bne t1, zero, wrong     # uses t1 straight away: must NOT branch
    li a0, 11
    j finish
wrong:
    li a0, 99
finish:     # expected result is ???
    bne a0, zero, finish    # loop forever