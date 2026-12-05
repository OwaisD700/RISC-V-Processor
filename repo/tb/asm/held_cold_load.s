.text
.globl main
main:
    # A cold miss holds EX while its forwarded rs1 disappears from WB.
    addi t0, zero, 42
    lw t2, 256(zero)
    addi a0, t0, 1
done:
    j done
