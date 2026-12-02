.text
.globl main
main:
    li a0, 0
    jal ra, func            # call: jumps to func, ra = address of the next line
    addi a0, a0, 1          # runs once, AFTER func returns
    j finish
func:
    addi a0, a0, 10
    jalr zero, 0(ra)        # return (this is what "ret" means)
    addi a0, a0, 100        # wrong path after jalr: must NOT run
    addi a0, a0, 200        # wrong path after jalr: must NOT run
finish:     # expected result is ???
    bne a0, zero, finish    # loop forever