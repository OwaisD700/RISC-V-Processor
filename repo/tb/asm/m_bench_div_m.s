# Same operands and result register as the RV32I long-division program
.text
.globl _start
_start:
    li t0, 12184515
    li t1, 987
    div t2, t0, t1
    mv a0, t2
done:
    j done
