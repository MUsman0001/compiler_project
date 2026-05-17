# Compiler Concept Justification

| Concept | Role in Mini Compiler | Real-compiler analogy | Benefit |
|---------|----------------------|------------------------|---------|
| Lexical analysis | `Lexer` scans characters into tokens | `flex`, Clang lexer | Separates character-level rules from grammar; fast linear scan |
| Syntax analysis | `Parser` builds AST from tokens | `bison`, recursive descent in GCC front ends | Enforces language syntax before semantics |
| Regex / automata | Identifier and integer patterns in `docs/automata.md` | Token definitions in lexical specs | Precise, testable token recognition |
| FIRST / FOLLOW | `FirstFollow` class; drives LL(1) parsing decisions | Table generation for LL/LR tools | Predictive parsing without backtracking |
| Predictive parsing | Recursive-descent LL(1) parser in `parser.cpp` | Hand-written parsers in many compilers | Modular, one function per nonterminal |
| Symbol table | `SymbolTable` with scoped hash maps | LLVM symbol tables, semantic scopes | Name resolution and declaration checking |
| Error handling | `ErrorReporter` with line/column | Diagnostic engine in Clang | User-friendly multi-phase errors |
| IR (three-address code) | `IRGenerator` emits temporaries and labels | LLVM IR builder, GCC GIMPLE | Machine-neutral program representation |
