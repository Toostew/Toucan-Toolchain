# Toucan-Toolchain
 
A from-scratch educational toolchain for a small C-like language, written in C++17 and targeting 32-bit RISC-V.
 
> **Work in progress.** **The compiler works:** it turns source into RV32IM assembly that assembles and runs correctly. The linker and loader are still to come. See [Project status](#project-status).
 
---
 
 
 
## What's a toolchain?
 
When you write a C program and run `gcc main.c`, it looks like one step. It's really a chain of separate programs, each handing its output to the next:
 
- A **preprocessor** handles `#include`, `#define` and comments.
- A **compiler** turns the source into assembly.
- An **assembler** turns assembly into machine code, in object files.
- A **linker** stitches object files together into one program.
- A **loader** puts that program into memory so it can run.
 
Together they're a **toolchain**. I use these every day, and the best way I know to understand something is to build it. So this is my attempt at the chain, one stage at a time, for a language small enough to finish. I've come to call it Toucan Toolchain, purely because I love Toucans (they are my favourite bird).
 
<p align="center">
  <img src="https://github.com/user-attachments/assets/0e1308e8-86b3-4b94-a622-7aaf40eed43f" title="Toucan" width="100%">
  <br>
  <sub>Toucans: The bird of all time</sub>
</p>
 
---
 
## The pipeline
 
```
source.c
   |
   v
preprocessor            includes, macros, comments          [working]
   |
lexer                   text -> tokens                      [working]
   |
parser                  tokens -> AST                       [working]
   |
semantic analysis       does the program make sense?        [working]
   |
stack layout            where does each variable live?      [working]
   |
IR generation           tree -> flat instruction list       [working]
   |
register allocation     virtual -> real registers           [working]
   |
frame sizing            final stack frame size              [working]
   |
assembly emission       IR -> RISC-V text                   [working]
   |
assembler               GNU's, to begin with                [planned]
   |
linker -> loader        my own                              [planned]
```
 
The preprocessor, the lexer and the rest of the compiler are three separate executables that pass text files to each other. This is deliberate: it makes each stage visible, and you can open the file between two stages and read it.
 
---
 
## Project status
 
| Stage | State |
|---|---|
| Preprocessor | Works, with [known limits](#known-issues) |
| Lexer | Works, with [known limits](#known-issues) |
| Parser | Works |
| Semantic analysis | Works |
| Stack layout | Slots are assigned for parameters and locals |
| IR generation | Works for the whole language |
| Register allocation | Live ranges, `t0`-`t4` assignment, spills and call saves |
| Frame sizing | Spill and call-save regions, rounded to 16 bytes |
| Assembly emission | RV32IM for the whole language, with [known limits](#known-issues) |
| Assembler, linker, loader | Planned |
 
---
 
## Building and running
 
You need CMake 4.0 or newer and a C++17 compiler.
 
```bash
cmake -B build
cmake --build build
```
 
Then run the three stages in order:
 
```bash
./build/preprocessor/preprocessor program.c program.pp
./build/lexer/lexer program.pp program.lx
./build/parser/parser program.lx
```
 
The last step prints any errors and warnings, a dump of the syntax tree, and for each function its stack frame, IR, live ranges, register assignments and call saves. The assembly comes last, under `--rv32im instructions--`.
 
To assemble it, copy that section into a `.s` file, add these two lines at the top, and run a RISC-V assembler:
 
```asm
.text
.globl main
```
 
```bash
riscv64-unknown-elf-gcc -march=rv32im -mabi=ilp32 -c program.s -o program.o
```
 
---
 
## The language
 
A small subset of C. This program goes through the whole front end:
 
```c
#define LIMIT 10
 
// sum the numbers below LIMIT
int add(int a, int b) {
    return a + b;
}
 
int main() {
    int total = 0;
    for (int i = 0; i < LIMIT; i = i + 1) {
        total = add(total, i);
    }
    return total;
}
```
 
### What's in it
 
- **Types:** `int` (32-bit signed), `bool`, and `void` for functions.
- **Statements:** variable declarations, expression statements, `if` / `else if` / `else`, `while`, `for`, `return`.
- **Functions:** up to 8 parameters, including recursion and calls to functions defined later in the file.
- **Operators**, from loosest to tightest binding:
 
| Operators | Operands | Result |
|---|---|---|
| `=` (right associative) | matching types | that type |
| `\|\|` | `bool` | `bool` |
| `&&` | `bool` | `bool` |
| `==` `!=` | two `int`s or two `bool`s | `bool` |
| `<` `>` `<=` `>=` | `int` | `bool` |
| `+` `-` | `int` | `int` |
| `*` `/` | `int` | `int` |
| `!`, unary `-` | `bool`, `int` | `bool`, `int` |
 
The full grammar, in BNF, is in [`parser/language.txt`](parser/language.txt).
 
### What's deliberately left out (for now)
 
Pointers, arrays, structs, strings, characters, global variables, `%`, `break`, `continue`, block comments, and `++` / `+=` style operators.
 
### Where it differs from C
 
- Every variable **must be initialised** when declared.
- `int` and `bool` never convert into each other. `if (1)` is an error.
- **No shadowing:** an inner scope can't reuse a name that's visible from an outer one. Sibling scopes can.
- All three parts of a `for` are required, and the first must be a declaration.
- `if`, `else`, `while` and `for` always need braces.
 
---
 
## Preprocessor
 
Source code in, plainer source code out. It reads line by line and handles three directives:
 
```c
#include helpers.c      // no quotes, no spaces in the name
#define SIZE 16
#undefine SIZE
```
 
It strips `//` comments and expands macros as whole words.
 
**Includes** are handled with a stack of open files. Reading an `#include` pushes the new file, and reaching its end pops back to the previous one. If a file is included while it's already on the stack, that's a cycle, and the preprocessor stops with an error instead of looping forever.
 
**No quotes around file names** was a trade-off. Supporting names with spaces means handling quoted strings, so I banned spaces instead and may revisit it.
 
---
 
## Lexer
 
The lexer turns text into **tokens**: the words and punctuation of the language. It writes one token per line, with its type, text and source line:
 
```
INT int 4
IDENTIFIER add 4
LPAREN ( 4
INT int 4
IDENTIFIER a 4
```
 
It walks each line a character at a time, collecting characters until it hits whitespace or a symbol. Two-character operators (`==`, `!=`, `<=`, `>=`, `&&`, `||`) are handled by peeking one character ahead.
 
Keeping the line number on every token is what lets later stages say *where* something went wrong.
 
---
 
## Parser
 
The parser is a hand-written **recursive descent** parser with one token of lookahead. It turns the token stream into an **Abstract Syntax Tree (AST)**.
 
The idea is simple: one function per grammar rule, and the functions call each other. Precedence comes from the order of the calls:
 
```
parseExpression -> parseLgOR -> parseLgAND -> parseLgEquality -> parseLgComparator
    -> parsePlusMinus -> parseMultiplication -> parseUnary -> parseBase
```
 
The deeper a function is in that chain, the tighter its operator binds. So in `a + b * c`, the multiplication ends up lower in the tree and gets evaluated first.
 
The parser only checks **syntax**. Whether `y` was ever declared is not its problem. It stops at the first syntax error.
 
### The AST
 
Every node is a class deriving from `Node`, and children are owned through `std::unique_ptr`, so freeing the root frees the whole tree.
 
Passes over the tree use the **visitor pattern**. Each pass is its own class, and the nodes don't need to know what any pass does:
 
| Visitor | Job |
|---|---|
| `DumpVisitor` | Prints the tree |
| `SemanticVisitor` | Checks the program |
| `VariableVisitor` | Lays out stack slots and finds calls |
| `IRGenVisitor` | Generates the IR |
 
The IR has its own, separate visitor interface, `IRVisitor`:
 
| IR visitor | Job |
|---|---|
| `IRPrintVisitor` | Prints the IR with instruction numbers |
| `IRRegisterAllocatorVisitor` | Finds live ranges, assigns registers and sizes the frame |
| `EmitterVisitor` | Writes RISC-V assembly |
 
Here's the dump for `add`:
 
```
FUNCTION add(INT a, INT b) (INT) [2,4]
  BLOCK [2,4]
    RETURN [3]
      OP PLUS [3]
        VAR a [3]
        VAR b [3]
```
 
---
 
## Semantic analysis
 
A program can be perfectly grammatical and still be nonsense. This stage catches that, in two passes.
 
**Pass 1: signatures.** Collect every function into a table, so calls can be checked no matter the order of definition. There must be a parameterless `int main()`, and function names must be unique.
 
**Pass 2: bodies.** Walk each function, keeping a stack of scopes (one hash map per block). Among the things it rejects:
 
- undeclared or redeclared variables
- type mismatches, including non-`bool` conditions
- calls with the wrong number or types of arguments
- using a `void` result as a value, or returning one
- non-`void` functions that might not return
- more than 8 parameters
 
Unreachable code gets a warning.
 
Errors are collected rather than thrown, so you see them all at once. An expression that already failed is typed `UNKNOWN`, which stops one mistake from setting off a chain of follow-on errors.
 
### Linking uses to declarations
 
This is legal, and `x` is two different variables:
 
```c
if (a) { int x = 1; x = 2; }
if (b) { int x = 9; x = 3; }
```
 
The name alone can't tell them apart, but the declaration can. While checking, each variable use and assignment stores a pointer to the `VarDeclarationStatement` it refers to. Later stages never have to work out scoping again. For parameters the pointer is null and the name is the key, which is safe because a name can't be redeclared inside its function.
 
---
 
## Stack layout
 
Each function needs a **stack frame**: a chunk of memory for its saved registers and variables. `VariableVisitor` gives every parameter and local a 4-byte slot, and notes whether the function calls anything.
 
A **leaf** function (no calls) only has to save the caller's frame pointer. A non-leaf also has to save its return address. A non-leaf with two parameters looks like this:
 
```
          s0 ->  +----------------------+  (sp on entry)
        -4(s0)   | caller's s0          |
        -8(s0)   | return address       |  non-leaf only
       -12(s0)   | first parameter      |
       -16(s0)   | second parameter     |  <- currOffset = 16
                 +----------------------+
                   ...then locals, spill slots and call saves
```
 
Every offset is stored as a positive distance below `s0`, so a slot stored as `12` lives at `-12(s0)`. `currOffset` is the last slot used by this stage.
 
The key for a slot is a `std::variant<VarDeclarationStatement*, std::string>`: a declaration for a local, a name for a parameter.
 
---
 
## Intermediate representation
 
The AST is a tree, while assembly is a flat list. The IR is the step between: simple instructions that use as many **virtual registers** as they like, leaving the question of real registers for later.
 
`x = x + 1;` becomes:
 
```
V1 = Load x
V2 = const 1
V3 = V1 PLUS V2
Store x V3
```
 
Eleven instructions are enough to express the whole language:
 
| Instruction | Meaning |
|---|---|
| `Const` | Put a literal in a register |
| `Load` | Variable to register |
| `Store` | Register to variable |
| `Binary` | Operation on two registers |
| `Unary` | `!` or negation |
| `Label` | Mark a jump target |
| `Jump` | Jump unconditionally |
| `Branch` | Compare two registers, jump if true (not generated yet) |
| `BranchZero` | Jump if a register is zero |
| `CallIR` | Call a function |
| `Return` | Leave the function |
 
Each one is a class under a common parent, `IntermediateInstruction`. The output is a list of functions, each holding its own list of instructions.
 
### Lowering control flow
 
There's no `while` or `for` instruction, because labels and branches already cover them. This:
 
```c
while (i < 3) {
    i = i + 1;
}
```
 
becomes:
 
```
L1:
  V2 = Load i
  V3 = const 3
  V4 = V2 LESSTHAN V3
  BranchZero V4 L2
  V5 = Load i
  V6 = const 1
  V7 = V5 PLUS V6
  Store i V7
  Jump L1
L2:
```
 
`&&` and `||` are lowered the same way, because they **short-circuit**: the right side must not run if the left side already settles the answer. Here is `bool c = a && b;`:
 
```
  V4 = Load a
  BranchZero V4 L1
  V5 = Load b
  BranchZero V5 L1
  V3 = const 1
  Jump L2
L1:
  V3 = const 0
L2:
  Store c V3
```
 
### Rules the IR follows
 
- Register numbers restart in each function. Label numbers never do, since all functions end up in one assembly file.
- Register `0` means "none", as in a call to a `void` function.
- A register can be written on two different paths (`V3` above), so this is **not** SSA form.
- Numbers don't always appear in order. `&&` and `||` reserve their result register before visiting the operands.
 
---
 
## Register allocation
 
The IR uses as many virtual registers as it likes. The hardware doesn't, so this stage decides where each one really lives. It uses **linear scan**.
 
**1. Find live ranges.** Walk a function's instructions once. A virtual register's range starts at the first instruction that mentions it and ends at the last.
 
**2. Sort by start,** then go through the ranges in order:
 
- Registers whose range has ended are freed. A value's last reader can reuse its register for the result.
- If one of `t0`-`t4` is free, the new value takes it.
- If none is free, the new value **spills**: it gets a numbered stack slot instead. Spill numbers start at 0 in each function.
 
**3. Record call saves.** A called function may overwrite any `t` register. For each call, the allocator notes which values are in one *and* are still needed afterwards.
 
In `n * factorial(n - 1)`, the left `n` is loaded before the call and used after it:
 
```
 9)  V5 = Load n                  t3
10)  V6 = Load n                  t4
11)  V7 = const 1                 t2
12)  V8 = V6 MINUS V7             t2
13)  V9 = Call factorial(V8)      t2
14)  V10 = V5 MULTIPLY V9         t2
```
 
Only `V5` has to be saved around the call at instruction 13. `V8` is used up by the call, and `V9` doesn't exist until it returns.
 
The results are kept per function:
 
| Data | Answers |
|---|---|
| `tempRegMap` | Is this virtual register in a `t` register or a spill slot, and which? |
| `clobberedRegMap` | What is saved around the call at this instruction? |
| `spillCount` | How many spill slots does the frame need? |
 
A call with nothing to save has either an empty list or no entry at all.
 
Keeping it simple has costs. The value that spills is always the newest one, even if an older one lives longer, and spill slots are never reused.
 
---
 
## Frame sizing
 
The final size is only known **after** register allocation, because spilled values and call saves need slots too. They go below the variables:
 
```
s0
 |  header               caller's s0, return address
 |  params and locals    ends at currOffset
 |  spill slots          ends at saveBaseOffset
 v  call saves           one region, shared by every call
```
 
Nothing new has to be stored per slot. Each address follows from where its region starts:
 
| Slot | Distance below `s0` |
|---|---|
| Spill number `k` | `currOffset + 4 * (k + 1)` |
| `i`-th value saved by a call | `saveBaseOffset + 4 * (i + 1)` |
 
The save region only needs to fit the **largest** single call, since one call's values are restored before the next call saves anything:
 
```
frameSize = roundUp16(saveBaseOffset + 4 * longest save list)
```
 
Rounding to 16 bytes is required by the RISC-V calling convention.
 
---
 
## Back end
 
`EmitterVisitor` walks each function's IR and collects RISC-V assembly as a list of lines. Most IR instructions become one or two real ones.
 
### An example
 
```c
int add(int a, int b) {
    return a + b;
}
```
 
becomes:
 
```asm
add:
    addi sp, sp, -16        # prologue: claim the frame
    sw   s0, 12(sp)         # save the caller's frame pointer
    addi s0, sp, 16
    sw   a0, -8(s0)         # parameters go into their slots
    sw   a1, -12(s0)
    lw   t4, -8(s0)         # body
    lw   t3, -12(s0)
    add  t3, t4, t3
    add  a0, x0, t3         # return value
    j    .Ladd_epilogue
.Ladd_epilogue:
    lw   s0, -4(s0)
    addi sp, sp, 16
    ret
```
 
(Indented and commented here. The real output is plain.)
 
### Registers
 
| Registers | Used for |
|---|---|
| `t0`-`t4` | Allocated to virtual registers |
| `t5`, `t6` | Scratch, for moving spilled values in and out |
| `a0`-`a7` | Arguments and return values, never allocated |
| `s0` | Frame pointer |
 
Variables are **not** virtual registers. They live in their slots and are loaded when needed.
 
### Spills
 
The emitter uses three small helpers, so that no instruction has to deal with spilling itself:
 
1. Get a register holding each operand, loading it into `t5` or `t6` first if it was spilled.
2. Get a register for the result, which is `t5` if it will be spilled.
3. After the operation, store the result if it was spilled.
 
### Calls
 
1. Save the values that are still needed after the call.
2. Move the arguments into `a0`-`a7`.
3. `call`.
4. Restore the saved values.
5. Move the result out of `a0`.
 
### Comparisons
 
RISC-V only has "set if less than", so the rest are built from it:
 
| Source | Assembly |
|---|---|
| `a < b` | `slt d, a, b` |
| `a > b` | `slt d, b, a` |
| `a <= b` | `slt d, b, a` then `xori d, d, 1` |
| `a >= b` | `slt d, a, b` then `xori d, d, 1` |
| `a == b` | `xor d, a, b` then `seqz d, d` |
| `a != b` | `xor d, a, b` then `snez d, d` |
 
### Target
 
`-march=rv32im -mabi=ilp32`. The `M` extension provides `mul` and `div` for the language's `*` and `/`.
 
Hand-written examples of assembly are in [`parser/src/example`](parser/src/example).
 
---
 
## Assembler, linker and loader
 
*Planned.*
 
I plan to start with GNU's assembler, and write my own linker and loader.
 
---
 
## Design decisions
 
| Decision | Why | Cost |
|---|---|---|
| Separate executables with text files between them | Every intermediate result can be read | Each stage re-reads and re-parses a file |
| Hand-written recursive descent | Maps directly onto the grammar, and I learn how parsing works | Every grammar change is a code change |
| Initialisers required | No uninitialised variables to reason about | Slightly more verbose programs |
| No shadowing | Simpler scoping rules | Less like C |
| Declaration pointers on AST nodes | Scoping is resolved once | The AST carries semantic results |
| A separate IR | Lowering, allocation and emission are separate problems | One more representation to maintain |
| IR classes under a common parent | Consistent with the AST | More boilerplate than `std::variant` |
| Variables stay in memory | Simple, predictable allocation | Many redundant loads and stores |
| Linear scan | One pass over sorted ranges, easy to follow | Weaker choices than graph colouring |
| Correct IR first, optimise later | Every node is lowered the same simple way | Redundant jumps and extra comparisons |
 
---
 
## Known issues
 
- The emitter doesn't write `.text`, `.globl main` or a `.s` file yet; the assembly is printed with the rest of the output.
- There is no startup code yet, so running a program needs an entry point that calls `main`.
- A macro used inside another macro's expansion may or may not be expanded, depending on internal ordering.
- Only `//` comments are supported, and `//` is treated as a comment wherever it appears.
- Semantic errors don't stop the pipeline (kept that way for debugging): layout and IR generation still run, and the exit code is still 0.
- Syntax errors end the parser with an uncaught exception.
 
---
 
## Roadmap
 
1. Write a complete `.s` file.
2. Stop the pipeline on semantic errors.
3. Linker and loader.
4. **v2:**
   - let leaf functions skip saving parameters
   - fuse comparisons into `Branch`
   - remove redundant jumps, unused labels and repeated loads
   - add an `emit` helper to the IR generator
   - reuse spill slots
   - optimisation passes, including deliberate use of callee-saved registers
 
---
 
## Repository layout
 
```
preprocessor/    the preprocessor executable
lexer/           the lexer executable
parser/          parser, AST, visitors, and the grammar
  src/example/   hand-written RISC-V assembly
```
 
Each stage also has a `readme.txt` with my notes on its design and the C++ I learnt along the way.
 
 
 
 
