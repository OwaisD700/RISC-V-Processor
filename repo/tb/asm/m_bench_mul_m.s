# Same operands and result register as the RV32I shift-and-add program
.text
.globl _start
_start:
    li t0, 12345
    li t1, 987
    mul t2, t0, t1
    mv a0, t2
done:
    j done
