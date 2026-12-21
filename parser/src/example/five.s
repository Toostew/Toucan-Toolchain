    .text
    .globl five
five:
    addi sp, sp, -16        # allocate the 16-byte frame
    sw   s0, 12(sp)         # save the caller's s0 (this is -4(s0))
    addi s0, sp, 16         # s0 = top of frame = sp before the allocation
    li   a0, 5              # the return value goes in a0
    j    .Lfive_epilogue    # every return jumps to the shared epilogue
.Lfive_epilogue:
    lw   s0, 12(sp)         # restore the caller's s0
    addi sp, sp, 16         # free the frame
    ret