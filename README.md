# Lille Compiler — Scanner, Parser, Semantic Analysis & PAL Code Generation

A C++20 compiler for the **Lille programming language**, developed for **CSC-4510 — Programming Language Design** at High Point University.

The project implements a scanner, recursive-descent parser, static semantic analysis with a scoped symbol table, and **Scheme 2 error recovery using FIRST/FOLLOW synchronization**. An optional Code Generation extension translates a supported subset of Lille into executable **PAL** instructions.

## Features

| Component | Implementation |
| --- | --- |
| Lexical analysis | Tokenization of identifiers, literals, keywords, operators, and lexical error reporting |
| Syntax analysis | Recursive-descent parsing of Lille programs and expressions |
| Semantic analysis | Type checking, declaration/use checking, procedure/function and parameter checks, and scoped name resolution |
| Symbol table | Scope-aware array of binary search trees (BSTs), including nested-scope output |
| Error recovery | FIRST/FOLLOW-based synchronization to report multiple syntax errors and handle EOF safely |
| PAL generation (bonus) | Automatic code generation for a supported subset of Lille, including expressions, variables, I/O, conditionals, and loops |

## Project layout

```text
lille-compiler/
└── Project starter code/
    ├── Compiler starter kit/
    │   ├── scanner.cpp / scanner.h
    │   ├── parser.cpp / parser.h
    │   ├── id_table.cpp / id_table.h
    │   ├── code_gen.cpp / code_gen.h
    │   ├── compiler.cpp
    │   ├── makefile
    │   ├── Feedback_Tests/
    │   ├── Semantic_Tests/
    │   ├── Recovery_Tests/
    │   └── CodeGen_Tests/
    └── PAL/                  # PAL interpreter supplied for the course
```

Additional starter files, test programs, and phase-specific materials are retained within the project structure.

## Build and run

The compiler targets **C++20** and uses `g++` and `make`. On Linux or a compatible development environment, from the repository root:

```bash
cd "Project starter code/Compiler starter kit"
make -B
./compiler program1
```

A successful run reports the symbol table and ends with `0 errors found` for valid input. Invalid Lille programs receive lexical, syntax, or semantic diagnostics as appropriate.

### Generate PAL code

The optional backend emits PAL code only after successful lexical, syntax, and semantic checking:

```bash
./compiler -o CodeGen_Tests/bonus_arithmetic.pal CodeGen_Tests/bonus_arithmetic
cat CodeGen_Tests/bonus_arithmetic.pal
```

The compiler also generates a `<source>.pal` file by default when `-o` is omitted.

To run generated code with the **course-provided PAL interpreter**, build its C++ sources for your operating system. On Linux, if the interpreter directory contains incompatible precompiled `.o` files, rebuild them:

```bash
cd ../PAL
rm -f pal.o Memory_cell.o pal
g++ -std=c++20 -c pal.cpp -o pal.o
g++ -std=c++20 -c Memory_cell.cpp -o Memory_cell.o
g++ -o pal pal.o Memory_cell.o
./pal '../Compiler starter kit/CodeGen_Tests/bonus_arithmetic.pal'
```

The arithmetic demonstration prints **`Result: 23`**. Other examples include `bonus_if_else`, `bonus_elsif`, `bonus_while`, and `bonus_read`.

## Testing

Tests are grouped by compiler phase and behavior. Representative commands (from `Compiler starter kit`):

```bash
./compiler Semantic_Tests/valid_nested_scopes
./compiler Feedback_Tests/semantic_invalid_read_string
./compiler Recovery_Tests/recover_multiple
./compiler Recovery_Tests/recover_first
./compiler Recovery_Tests/recover_follow
./compiler Recovery_Tests/recover_eof
./compiler CodeGen_Tests/bonus_while
```

Expected behaviors include:

- **Nested scopes:** valid program; zero errors and symbol tables at successive scope exits.
- **Semantic error:** invalid `READ` target produces an error rather than successful compilation.
- **Multiple-error recovery:** distinct syntax errors are reported without abandoning subsequent valid statements.
- **FIRST/FOLLOW and EOF:** recovery synchronizes safely and does not read beyond the end of input.
- **Code Generation:** supported valid programs produce PAL; erroneous or unsupported programs are not presented as successfully generated executable code.

## Code Generation scope and limitations

The bonus backend supports many common constructs: primitive global variables, assignments, arithmetic and logical expressions, comparisons, `READ`, `WRITE` / `WRITELN`, `IF` / `ELSIF` / `ELSE`, `WHILE`, `FOR` (including reverse), general loops, and `EXIT` / `EXIT WHEN`.

**It is a supported subset, not a complete Lille backend.** In particular, user-defined procedures/functions, reference parameters, nested variable scopes, and some advanced expressions or declarations are not generated. For details, see [`CodeGen_Tests/README_CODE_GENERATION.md`](Project%20starter%20code/Compiler%20starter%20kit/CodeGen_Tests/README_CODE_GENERATION.md).

## Implementation notes

- **Parser:** recursive descent, with typed expression parsing and semantic checks.
- **Symbol table:** separate BST-based tables per scope level.
- **Recovery:** FIRST tokens allow the current construct to restart; FOLLOW tokens let the enclosing construct take over without consuming its boundary token.
- **PAL backend:** a second pass over validated Lille tokens emits stack-machine instructions, maps supported variables to storage locations, and backpatches conditional and loop jump targets.

## Author and acknowledgement

**Reda Benhaimoud**  
CSC-4510 — High Point University, Fall 2026

Developed as an individual course project using the instructor-provided Lille starter code and PAL interpreter. Original starter-code and instructor attribution is preserved in the respective source files.
