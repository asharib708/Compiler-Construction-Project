# Phase 4 Part 1 – Code Generation (1-to-1)

Files: `src/codegen.h` (AST -> assembly), `src/vm.h` (runs the assembly). Output: `<name>.asm`.

Target: a **stack machine**. Every AST node maps directly to instructions, no optimisation.

## Instruction set
| Instr | Effect |
|---|---|
| `PUSH n` | push constant |
| `LOAD x` / `STORE x` | push variable / pop into variable (variables start at 0) |
| `POP` | discard top (used by expression statements) |
| `ADD SUB MUL DIV` | pop b, pop a, push `a op b` (int32 wrap-around; `DIV` by 0 = runtime error) |
| `NEG` | negate top |
| `GT LT GE LE EQ NE` | pop b, pop a, push 1 or 0 |
| `JMP L` / `JZ L` | jump / pop and jump if zero |
| `L:` | label |
| `PRINT` | pop and print |
| `HALT` | stop |

## Translation rules
| Citu | Code |
|---|---|
| `int32 x;` | nothing |
| `x medalo e;` | `e` ; `STORE x` |
| `likho(e);` | `e` ; `PRINT` |
| `e;` | `e` ; `POP` |
| `agar (c) shuro A khatam` | `c` ; `JZ Lend` ; `A` ; `Lend:` |
| `... magar B` | `c` ; `JZ Lelse` ; `A` ; `JMP Lend` ; `Lelse:` ; `B` ; `Lend:` |
| `jabtak (c) shuro A khatam` | `Ls:` ; `c` ; `JZ Le` ; `A` ; `JMP Ls` ; `Le:` |
| `a + b` | `a` ; `b` ; `ADD` |

Example: `x medalo a + 5 * b;` -> `LOAD a  PUSH 5  LOAD b  MUL  ADD  STORE x`.
