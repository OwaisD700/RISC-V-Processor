# RV32I multiplication by shifting the multiplier and adding each set bit
.text
.globl _start
_start:
    li t0, 12345
    li t1, 987
    li t2, 0
loop:
    andi t3, t1, 1
    beq t3, zero, shift
    add t2, t2, t0
shift:
    slli t0, t0, 1
    srli t1, t1, 1
    bne t1, zero, loop
    mv a0, t2
done:
    j done
