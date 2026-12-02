.text
.globl main
main:
    li t0, 5                # t0 = 5
    li t1, 100              # something in between
    add a0, t0, t0          # uses t0 two instructions later (= 10)
    bne a0, zero, finish

finish:     # expected result is 10
    bne a0, zero, finish    # loop forever