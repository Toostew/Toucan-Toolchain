# for: int double_add(int a, int b) { return add(a, b) + add(a, b); }

    .text
    .globl double_add

double_add:                 # there are total 4 vars, s0, ra, a, b. 4 * 4 = 16 bytes
                            # prologue
    addi sp, sp, -32        # s0 (which will store the frame pointer of the caller), ra, a, b, and s1. all total to 20 Bytes, rounds up to 32.
    sw s0, 28(sp)           # save the caller's s0, at 12 bytes above relative to sp (sp + 12)
    addi s0, sp, 32         # s0 = top of frame = sp before the allocation. s0 = sp + 32
    sw ra, -8(s0)           # save current ra (We do this because we will be calling, and ra will be changed)
    sw s1, -12(s0)          # save s1 since we will be using it

    sw a0, -16(s0)           # store value at a0
    sw a1, -20(s0)          # store value at a1
    call add                # call add(a0,a1)
    add s1, x0, a0          # copy value at a0 to s1
    lw a0, -16(s0)           # load value from mem
    lw a1, -20(s0)
    call add
    add a0, a0, s1          # a0 = a0 + s1

                            # epilogue
    lw s1, -12(s0)          # restore s1
    lw ra, -8(s0)           # restore ra
    lw s0, -4(s0)           # restore s0
    addi sp, sp, 32         # free 32 bytes

    ret                     # return


#NOTE: Funnily enough, this exact example is when I realized that single-pass stack frame size calculation is not accurate, since it does not account for spillover
