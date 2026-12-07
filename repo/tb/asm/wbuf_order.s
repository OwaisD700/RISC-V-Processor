.text
.globl main
main:
    li t0, 0x400            # t0 = 0x400 (data memory address)
    li t1, 0x11111111
    sw t1, 0(t0)            # mem[0x400] = 0x11111111
    li t2, 0x22
    sb t2, 0(t0)            # then only lowest byte becomes 0x22
    lw a0, 0(t0)            # stores must reach memory in order: 0x11111122
    bne a0, zero, finish

finish:     # expected result is 0x11111122
    bne a0, zero, finish    # loop forever