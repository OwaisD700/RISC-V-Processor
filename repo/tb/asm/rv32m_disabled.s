.text
.globl main
main:
    li t0, 42
    li t1, 7
    li t2, 77
    li t3, 77
    # With M disabled, none of these instructions may update t2.
    .macro check op
        \op t2, t0, t1
        bne t2, t3, fail
    .endm
    check mul
    check mulh
    check mulhsu
    check mulhu
    check div
    check divu
    check rem
    check remu
    li a0, 43
    j done
fail:
    li a0, 1
done:
    j done
