this is the readme for the parser covering design choices and logic

what the parser is:
a recursive descent parser (top down) with one token of lookahead, so LL(1). it reads the token stream from the lexer and builds an AST. it only checks syntax. undeclared variables, type mismatches, missing returns and so on are handled later by the semantic analysis pass, not here. later stages (semantic analysis, and eventually codegen) walk the AST with visitors.

how recursive descent works here:
there is one function per grammar rule and they call each other. lower precedence rules are called first, and higher precedence rules sit further down the call chain. so in a + b * c the multiplication ends up deeper in the tree, which means it gets evaluated first.

[TODO: list the precedence levels from lowest to highest, and say which operators are left associative]

lexer note (deliberate choice for now)
though not a parser issue, the lexer creates identifiers through a very lax rule: any non-keyword separated by whitespace is an identifier, so stuff like !-!helloreturn is considered an identifier. the knock-on effect is that unspaced operators (a-b, !x, a!=b) can turn into one identifier instead of several tokens. for v1 the rule is to put spaces around every operator. fixing it properly means making the lexer operator aware, which i am leaving for later to keep the lexer simple.

line numbers:
tokens carry their line number. [TODO: confirm that AST nodes copy it from the tokens, since that is what lets the DumpVisitor print line ranges]

known loose ends (also deliberate for now)
- the BNF does not yet cover the initializer and for loop changes
- IfStatementType is redundant. the plan is to drop it and check whether the else branch is null instead

[TODO: error handling. does the parser stop at the first syntax error, or try to recover?]
[TODO: who owns the AST nodes, and why]

Compiler decisions:


c++ notes:
    in C++, lvalues are long lived values, think values that are allocated memory, have named variables, etc
    rvalues are temp values, they only exist for a brief moment, usually only to init an lvalue

    int x = 50; <-- x is an lvalue, 50 is an rvalue. x will continue to exist after this, but 50 will not

    std::move() does not actually move anything. Its only job is to perform a compile-time cast that converts
    an lvalue into an rvalue reference (T&&).

Additional compiler notes:
    A target triple is a hyphen-separated string that tells a compiler or build system what platform to compile code for, traditionally arch-vendor-os,
    though modern toolchains often add an ABI. The format is typically:
    • <arch>: CPU architecture (x86_64, aarch64, riscv64, i686).
    • <vendor>: Hardware/ecosystem maker or placeholder (unknown, pc, apple, none).
    • <os>: Operating system or environment (linux, freebsd, none).
    <arch>-<vendor>-<os>, ex: x86_64-unknown-linux
    for gnu's assembler this is additionally appended with the tool name, -as for assembler, -ld, -objdump, etc

-march=rv32i
    specifically tells which instruction set to use, in this case, rv32i. Since it does not include multiplication we'd need to include the M extension so it's -march=rv32im

-mabi=ilp32
    This selects the calling convention and data model, which gonna be honest I dont truly know. from Claude:
    "The -march flag decides what the hardware offers, and -mabi decides how software agrees to use it. For plain assembly, -mabi mostly records your choice in the ELF header,
    which is what the linker will later use to refuse to mix objects built under different conventions."

five.s:
    this is an example asm function written for rv32i, when decompiled using  riscv64-unknown-elf-objdump -d five.o (after it is compiled into object files),
    you get:
        00000000 <five>:
           0:   ff010113                addi    sp,sp,-16
           4:   00812623                sw      s0,12(sp)
           8:   01010413                addi    s0,sp,16
           c:   00500513                li      a0,5
          10:   0040006f                j       14 <.Lfive_epilogue>

        00000014 <.Lfive_epilogue>:
          14:   00c12403                lw      s0,12(sp)
          18:   01010113                addi    sp,sp,16
          1c:   00008067                ret

