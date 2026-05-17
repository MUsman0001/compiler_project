# Mini Compiler (C++)

AST-based mini compiler with lexical analysis, LL(1) predictive parsing, symbol table, type checking, and three-address IR generation.

## Build

```bash
cmake -S . -B build
cmake --build build
```

On Windows with Visual Studio:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Executable: `build/mcompiler` or `build/Release/mcompiler.exe`

## Usage

```bash
./build/mcompiler examples/valid/sample1.min --all
./build/mcompiler examples/valid/sample1.min --tokens
./build/mcompiler examples/valid/sample1.min --ast
./build/mcompiler examples/valid/sample1.min --check
./build/mcompiler examples/valid/sample1.min --ir
./build/mcompiler --first-follow
```

Note: for `--first-follow` any dummy path works; use `examples/valid/sample1.min` as first argument if required by your build — the driver skips reading when only FIRST/FOLLOW is requested if argc allows. Current driver: `mcompiler file --first-follow` still reads file; use `mcompiler x --first-follow` or run with a file.

## Language

- Types: `int`, `bool`
- Declarations: `int x, y;`
- Statements: assignment, `if`/`else`, `while`, `print(expr);`, blocks
- Expressions: arithmetic, comparisons, `&&`, `||`, `!`, unary `-`

See `docs/grammar.md` and `docs/justification.md`.
