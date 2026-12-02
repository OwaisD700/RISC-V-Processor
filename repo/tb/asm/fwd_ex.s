.text
.globl main
main:
    li t0, 5                # t0 = 5
    addi a0, t0, 1          # uses t0 straight away (= 6)
    bne a0, zero, finish

finish:     # expected result is 6
    bne a0, zero, finish    # loop forever