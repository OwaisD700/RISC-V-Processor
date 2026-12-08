.text
.globl main
main:
    li t0, 0x300            # t0 = 0x300 (data memory address)
    li t1, 1
    li t2, 2
    li t3, 3
    li t4, 4
    li t5, 5
    li t6, 6
    sw t1, 0(t0)            # 6 stores in a row which is more than a 4-entry buffer holds
    sw t2, 4(t0)
    sw t3, 8(t0)
    sw t4, 12(t0)
    sw t5, 16(t0)
    sw t6, 20(t0)
    lw a0, 0(t0)            # add them all back up, 1+2+3+4+5+6 = 21
    lw a1, 4(t0)
    add a0, a0, a1
    lw a1, 8(t0)
    add a0, a0, a1
    lw a1, 12(t0)
    add a0, a0, a1
    lw a1, 16(t0)
    add a0, a0, a1
    lw a1, 20(t0)
    add a0, a0, a1
    bne a0, zero, finish

finish:     # expected result is 21
    bne a0, zero, finish    # loop forever