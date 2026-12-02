.text
.globl main
main:
    li t0, 0x100
    li t1, 7
    sw t1, 0(t0)            # mem[0x100] = 7
    li t2, 10             # trap value can be anything except 7
    lw t2, 0(t0)            # t2 = 7
    beq t2, t1, good        # uses the loaded t2 straight away: must branch
    li a0, 99
    j finish
good:
    li a0, 13
finish:     # expected result is ???
    bne a0, zero, finish    # loop forever