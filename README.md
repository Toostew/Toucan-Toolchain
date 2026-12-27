# Toucan-Toolchain

A from-scratch toolchain for a small C-like language, written in C++17 and targeting 32-bit RISC-V.

> **Work in progress.** The front end works and stack frame layout is under way. The compiler does not emit assembly yet. See [Project status](#project-status).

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
stack layout            where does each variable live?      [in progress]
   |
IR generation           tree -> flat instruction list       [started]
   |
register allocation     virtual -> real registers           [planned]
   |
frame sizing            final stack frame size              [planned]
   |
assembly emission       IR -> RISC-V text                   [planned]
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
| IR generation | Visitor declared, not yet implemented |
| Register allocation onwards | Designed or planned, not written |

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

The last step currently prints any errors and warnings, a dump of the syntax tree, and the stack frame of each function.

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
| `IRGenVisitor` | Will generate the IR |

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

A **leaf** function (no calls) only has to save the caller's frame pointer. A non-leaf also has to save its return address:

```
          s0 ->  +----------------------+  (caller's sp)
        -4(s0)   | caller's s0          |
        -8(s0)   | return address       |  non-leaf only
       -12(s0)   | first parameter      |
       -16(s0)   | ...then locals       |
                 +----------------------+
```

A slot is stored as an offset `n`, meaning the address `-(n + 4)(s0)`. The key for a slot is a `std::variant<VarDeclarationStatement*, std::string>`: a declaration for a local, a name for a parameter.

---

## Intermediate representation

*In progress.*

The AST is a tree, while assembly is a flat list. The IR is the step between: simple instructions that use as many **virtual registers** as they like, leaving the question of real registers for later.

`x = x + 1;` becomes:

```
v1 = load x
v2 = const 1
v3 = binary PLUS v1, v2
store x, v3
```

Eleven instructions are enough to express the whole language:

| Instruction | Meaning |
|---|---|
| `const` | Put a literal in a register |
| `load` | Variable to register |
| `store` | Register to variable |
| `binary` | Operation on two registers |
| `unary` | `!` or negation |
| `label` | Mark a jump target |
| `jump` | Jump unconditionally |
| `branch` | Compare two registers, jump if true |
| `branchZero` | Jump if a register is zero |
| `call` | Call a function |
| `return` | Leave the function |

There's no `while` or `for` instruction, because labels and branches already cover them:

```
start:
    v1 = <condition>
    branchZero v1, end
    <body>
    jump start
end:
```

Each instruction will be a class under a common parent, matching how the AST is built.

---

## Back end

*Designed, not yet written.*

### Register allocation

- `t0`-`t4` hold values.
- `t5` and `t6` are reserved as scratch registers.
- `a0`-`a7` are never in the allocation pool.
- Variables are **not** virtual registers. They live in their slots and are loaded when needed.
- When no register is free, a value spills to a stack slot.
- Live registers are saved around calls.

### Code generation

- `s0` is the frame pointer.
- Parameters are copied from `a0`-`a7` into their slots on entry.
- Each function has **one shared epilogue**, and every `return` jumps to it.
- Comparisons used as conditions fuse directly into branch instructions.
- `&&` and `||` short-circuit.
- Output is assembly **text**, which I can read and check with GNU tools.

### Frame size

The final size is only known **after** register allocation, because spills need slots too:

```
frame = roundUp16(header + 4 * (params + locals + peak spill slots))
```

Rounding to 16 bytes is required by the RISC-V calling convention.

### Target

`-march=rv32i -mabi=ilp32`. Since the language has `*` and `/`, which base RV32I has no instructions for, I'm considering moving to **RV32IM**.

Hand-written examples of the assembly I'm aiming for are in [`parser/src/example`](parser/src/example).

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

---

## Known issues

- **Identifiers can't contain digits.** `x1` is split into `x` and `1`, which gives a syntax error.
- Macros aren't expanded when next to `*`, `/`, `!`, `&` or `|` (as in `2*SIZE`).
- A macro's expansion can be expanded again by a later macro.
- Only `//` comments are supported, and `//` is treated as a comment wherever it appears.
- Semantic errors don't stop the pipeline, and the exit code is still 0.
- Syntax errors end the parser with an uncaught exception.
- The stack frame printout reads old fields, so it shows no variables and a placeholder size of 5.

---

## Roadmap

1. Finish IR generation, with a printer to test it.
2. Register allocation and frame sizing.
3. Assembly emission, checked with GNU tools.
4. Linker and loader.
5. **v2:** let leaf functions skip saving parameters, and add optimisation passes.

---

## Repository layout

```
preprocessor/    the preprocessor executable
lexer/           the lexer executable
parser/          parser, AST, visitors, and the grammar
  src/example/   hand-written RISC-V assembly
```

Each stage also has a `readme.txt` with my notes on its design and the C++ I learnt along the way.
