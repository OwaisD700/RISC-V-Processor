.text
.globl main
main:
    # --- divide by zero (positive dividend) ---
    li   t0, 7              # dividend
    li   t1, 0              # divisor
    div  t2, t0, t1
    li   t3, -1            # spec: x / 0
    bne  t2, t3, fail
    divu t2, t0, t1
    li   t3, -1            # spec: x / 0, unsigned
    bne  t2, t3, fail
    rem  t2, t0, t1
    li   t3, 7            # spec: x % 0
    bne  t2, t3, fail
    remu t2, t0, t1
    li   t3, 7
    bne  t2, t3, fail

    # --- divide by zero (negative dividend) ---
    li   t0, -5
    rem  t2, t0, t1
    li   t3, -5            # does the sign survive?
    bne  t2, t3, fail

    # --- signed overflow: INT_MIN / -1 ---
    li   t0, 0x80000000     # INT_MIN
    li   t1, -1
    div  t2, t0, t1
    li   t3, 0x80000000
    bne  t2, t3, fail
    rem  t2, t0, t1
    li   t3, 0
    bne  t2, t3, fail

    li   a0, 2            # pass code: pick a value that can't be confused with fail (1) or reset (0)
    j    done
fail:
    li   a0, 1
done:
    j    done