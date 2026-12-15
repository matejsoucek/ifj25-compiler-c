# IFJ25 Compiler

A compiler for **IFJ25**, an imperative, Wren-based language, written in C. It translates source code into the IFJcode25 intermediate code, which then runs in the course interpreter. Team project for the *Formal Languages and Compilers* (IFJ) course at FIT BUT, 2025.

## Architecture

- **Scanner** (`src/scanner.c`) – lexical analysis, turns the source into tokens
- **Parser** (`src/parser.c`) – recursive-descent syntax analysis that builds the AST
- **Precedence analysis** (`src/precedence_analysis.c`) – bottom-up parsing of expressions
- **Symbol table** (`src/symtable.c`) – hash table with double hashing
- **Code generator** (`src/codegenerator.c`) – generates IFJcode25 from the AST

## My contribution

I wrote the **code generator**. It translates the AST (functions, variables, control flow, expressions and built-in function calls) into IFJcode25.

## Build

```bash
cd src
make            # builds IFJ25_compiler
./IFJ25_compiler < program.wren > program.ifjcode
```

## Tests

- **Unit tests** – GoogleTest, built with CMake (`tests/unit`)
  ```bash
  cmake -B build && cmake --build build && ./build/run_tests
  ```
- **End-to-end tests** – pytest (`tests/e2e`). They need the IFJcode25 interpreter from the course, saved as `tests/ifj_code_interpret`.
  ```bash
  pytest tests/e2e/
  ```

## Authors

Matěj Souček, Filip Vondrák, Oleksandr Bondar, Mykola Bondar
