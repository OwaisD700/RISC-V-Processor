.text
.globl main
main:
    li a0, 0
    li t0, 1
    bne t0, zero, target    # always taken
    addi a0, a0, 100        # wrong path: must NOT run
    addi a0, a0, 200        # wrong path: must NOT run
target:
    addi a0, a0, 5
finish:     # expected result is ??? a0 = 5
    bne a0, zero, finish    # loop forever
