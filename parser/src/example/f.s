    .text
    .globl f
f:                          # 3 vars in stack, s0, x (arg), y (local)
    addi sp, sp, -16        # reserve 16 bytes (4 words)
    sw s0, 12(sp)           # store s0 of caller
    addi s0, sp, 16         # move s0 up 16 bytes relative to sp
    sw a0, -8(s0)           # store the first arg found at a0a

    lw t0, -8(s0)           # load arg into t0
    addi t0, t0, 1          # add the value at t0 with 1
    sw t0, -12(s0)          # store value at t0
    add a0, t0, t0          # add the t0 again, send to a0 (return reg)
    j .Lf_epilogue          # jump to shared epilogue

.Lf_epilogue:
    lw s0, -4(s0)           # load caller s0
    addi sp, sp, 16         # reclaim back 16 bytes
    ret                     # shorthand for jalr x0, 0(x1)

