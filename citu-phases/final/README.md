# C-itu Compiler

Phases: 1 docs · 2 lexer+parser · 3 semantic analyzer · 4.1 code gen (1-to-1) · 4.2 optimized code gen · UI

## Build
    g++ -std=c++17 -O2 -o citu src/main.cpp        (Windows: -o citu.exe)

## Command line
    ./citu examples/ex4_optimize.citu --run          run optimized code (-O1, default)
    ./citu examples/ex4_optimize.citu -O0 --run      run the 1-to-1 code
Output program text -> stdout. Compiler messages -> stderr.
Generated files next to the source: .tokens .ast .symtab .asm .opt.ast .opt.asm

## UI (needs Python 3 with tkinter)
    python ui/citu_ui.py        (Ctrl+Enter = run; builds the compiler automatically if missing)

## Pipeline
source -> Lexer -> tokens -> Parser -> AST -> Semantic (symbol table, errors)
       -> CodeGen -> .asm (1-to-1)
       -> Optimizer (AST folding + peephole) -> .opt.asm
       -> VM (stack machine) runs either one

Docs: doc/phase1.md, doc/phase3.md, doc/phase4a.md, doc/phase4b.md
