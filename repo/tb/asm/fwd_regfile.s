.text
.globl main
main:
    li t0, 9                # t0 = 9
    li t1, 1                # something in between
    li t2, 2                # something in between
    add a0, t0, t0          # uses t0 three instructions later (= 18)
    bne a0, zero, finish

finish:     # expected result is 18
    bne a0, zero, finish    # loop forever