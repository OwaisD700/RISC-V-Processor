.text
.globl main
main:
    # A write-through store holds EX while its forwarded rs2 leaves WB.
    addi t1, zero, 1
    addi t0, zero, 42
    sw zero, 256(zero)
    add a0, t1, t0
done:
    j done
