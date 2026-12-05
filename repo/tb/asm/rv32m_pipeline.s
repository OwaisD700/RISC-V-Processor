.text
.globl main
main:
    # A cold load can erase a WB forward while a divide waits in EX.
    li t1, 7
    li t0, 42
    lw t4, 0(zero)
    div t2, t0, t1
    li t3, 6
    bne t2, t3, fail
    mul t2, t2, t1
    bne t2, t0, fail

    # Consecutive divisions, including a dependent numerator and a store.
    li t3, -101
    div t4, t3, t1
    rem t5, t3, t1
    add t6, t4, t5
    li t3, -17
    bne t6, t3, fail
    div t5, t4, t1
    sw t5, 64(zero)
    lw t6, 64(zero)
    div t4, t6, t5
    li t3, 1
    bne t4, t3, fail

    # The three upper products distinguish signed, mixed and unsigned operands.
    li t0, -2
    li t1, -3
    mulh t2, t0, t1
    bne t2, zero, fail
    mulhsu t2, t0, t1
    bne t2, t0, fail
    mulhu t2, t0, t1
    li t5, -5
    bne t2, t5, fail
    li t1, 3
    divu t2, t0, t1
    li t5, 0x55555554
    bne t2, t5, fail
    remu t2, t0, t1
    li t5, 2
    bne t2, t5, fail

    # A taken branch must flush a divide on the wrong path.
    li t6, 43
    beq t3, t4, passed
    div t6, t0, t1
fail:
    li a0, 1
    j done
passed:
    mv a0, t6
done:
    j done
