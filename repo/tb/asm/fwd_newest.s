.text
.globl main
main:
    li t0, 1                # t0 = 1
    li t0, 2                # t0 = 2, the newer value
    add a0, t0, t0          # must use the newer t0 (= 4, not 2)
    bne a0, zero, finish

finish:     # expected result is 4
    bne a0, zero, finish    # loop forever