.text
.globl main
main:
    li t1, 7                # t1 = 7
    addi zero, zero, 5      # writing x0 does nothing
    add a0, zero, t1        # x0 is still 0 (= 7, not 12)
    bne a0, zero, finish

finish:     # expected result is 7
    bne a0, zero, finish    # loop forever