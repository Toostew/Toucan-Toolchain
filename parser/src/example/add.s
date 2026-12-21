#for add(int a, int b) { return a + b}

    .text
add:                        # there are 3 vars in the stack, s0, a and b
                            # prologue
    addi sp, sp, -16        # s0 (which will store the frame pointer of the caller), a, b all total to 12 Bytes, rounds up to 16. sp moves down 16 bytes to lower address
    sw   s0, 12(sp)         # save the caller's s0, at 12 bytes above relative to sp (sp + 12)
    addi s0, sp, 16         # s0 = top of frame = sp before the allocation. s0 = sp + 16
    sw   a0, -8(s0)         # save a0 to stack
    sw   a1, -12(s0)        # save a1 to stack

    lw t0, -8(s0)           # load into t0
    lw t1, -12(s0)          # load into t1
    add a0, t1, t0          # add together arguments registers, a0 = a0 + a1. Note that a0 is the return reg

.Ladd_epilogue:
    lw s0, -4(s0)           # load back caller's s0 in preparation for function return
    addi sp, sp, 16         # free back the 16 bytes
    ret                     # return, this is a pseudoinstruction and is shorthand for a jalr



    #NOTE: technically with leaf we need not store arguments since there is no risk of future callees clobbering them
    # additionally, temp regs need to be enforced such that we only ever allocate free temp regs

