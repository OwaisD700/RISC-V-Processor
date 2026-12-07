# The three 1 KiB-spaced lines map to one two-way L1 set and three L2 sets.
# run_d_checks.py initialises their first bytes to 7, 11 and 13.
.text
.globl main
main:
    li s0, 0x10000
    li s1, 0x10400
    li s2, 0x10800
    li s3, 8
    li s4, 0
loop:
    lbu t0, 0(s0)
    lbu t1, 0(s1)
    lbu t2, 0(s2)
    add s4, s4, t0
    add s4, s4, t1
    add s4, s4, t2
    addi s3, s3, -1
    bne s3, zero, loop
    mv a0, s4
done:
    j done
