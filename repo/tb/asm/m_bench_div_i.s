# RV32I binary long division of positive integers, one dividend bit per step
.text
.globl _start
_start:
    li t0, 12184515
    li t1, 987
    li t2, 0           # quotient
    li t3, 0           # remainder
    li t4, 32
loop:
    srli t5, t0, 31
    slli t0, t0, 1
    slli t3, t3, 1
    or t3, t3, t5
    slli t2, t2, 1
    bltu t3, t1, next
    sub t3, t3, t1
    ori t2, t2, 1
next:
    addi t4, t4, -1
    bne t4, zero, loop
    mv a0, t2
done:
    j done
