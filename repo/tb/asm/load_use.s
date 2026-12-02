.text
.globl main
main:
    li t0, 0x100            # t0 = 0x100 (data memory address)
    li t1, 41               # t1 = 41
    sw t1, 0(t0)            # mem[0x100] = 41
    lw t2, 0(t0)            # t2 = 41
    addi a0, t2, 1          # uses the loaded value straight away (= 42)
    bne a0, zero, finish

finish:     # expected result is 42
    bne a0, zero, finish    # loop forever