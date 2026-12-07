# Checks the new byte, the stored word and forwarding with binc on or off.
# a0 = 1 when enabled, 2 when disabled, 99 on an inconsistent result.
.text
.globl main
main:
    li s0, 0x100
    li t0, 0x7f55ff7e
    sw t0, 0(s0)
    li t3, 42
    li t1, 1
    .insn r 0x0b, 0, 0, t3, s0, t1  # increment byte 1: 0xff -> 0
    addi t4, t3, 1                 # immediately consume the returned byte
    li t2, 42
    beq t3, t2, off
    bne t3, zero, fail
    li t2, 1
    bne t4, t2, fail
    li t1, 3
    .insn r 0x0b, 0, 0, t3, s0, t1  # 0x7f -> 0x80 (unsigned return)
    .insn r 0x0b, 0, 0, x0, s0, t1  # rd = x0 still increments the bin
    li t2, 128
    bne t3, t2, fail
    .insn r 0x0b, 1, 0, t3, s0, t1  # reserved funct3 and funct7 must be inert
    .insn r 0x0b, 0, 2, t3, s0, t1
    bne t3, t2, fail
    lw t0, 0(s0)
    li t2, 0x8155007e
    bne t0, t2, fail
    # Increment an initially cold line, reading both address operands from a load.
    li t1, 0x1000
    sw t1, 4(s0)
    lw t1, 4(s0)
    .insn r 0x0b, 0, 0, t3, t1, t1
    li t2, 1
    bne t3, t2, fail
    li t2, 0x2000
    lbu t0, 0(t2)
    bne t0, t3, fail
    # A flushed wrong-path instruction must never reach the sequencer.
    beq zero, zero, target
    .insn r 0x0b, 0, 0, x0, t2, zero
target:
    lbu t0, 0(t2)
    bne t0, t3, fail
    li a0, 1
    j done
off:
    li t2, 43
    bne t4, t2, fail
    lw t0, 0(s0)
    li t2, 0x7f55ff7e
    bne t0, t2, fail
    li a0, 2
    j done
fail:
    li a0, 99
done:
    j done
