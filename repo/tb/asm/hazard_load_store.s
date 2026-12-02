.text
.globl main
main:
    li t0, 0x100            # data memory address
    li t1, 25
    sw t1, 0(t0)            # mem[0x100] = 25
    lw t2, 0(t0)            # t2 = 25
    sw t2, 4(t0)            # store the value that was ONLY JUST loaded
    lw a0, 4(t0)            # read it back
    bne a0, zero, finish

finish:     # expected result is 25
    bne a0, zero, finish    # loop forever