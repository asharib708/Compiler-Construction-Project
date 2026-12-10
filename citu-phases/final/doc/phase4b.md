# Phase 4 Part 2 – Slightly Optimised Code Generation

File: `src/optimizer.h`. Outputs: `<name>.opt.ast` (optimised tree) and `<name>.opt.asm`.
Same target machine / instruction set as Part 1. The 1-to-1 `.asm` is still produced for comparison.

## Level 1: on the AST
| Optimisation | Example |
|---|---|
| Constant folding | `2 * 3 + 4` -> `10`, `5 > 3` -> `1` |
| Algebraic simplification | `x+0`, `0+x`, `x-0`, `x*1`, `1*x`, `x/1` -> `x`; `x*0` -> `0`; `--x` -> `x` |
| Dead branch removal | `agar (1)` keeps only the then-code; `agar (0)` keeps only the else-code |
| Dead loop removal | `jabtak (0) ...` removed |
| Dead statement removal | `x > 10;` (no side effect) removed |

(Division is only folded when the divisor is not 0, so runtime errors are preserved.)

## Level 2: peephole on assembly (repeated until nothing changes)
| Pattern | Replacement |
|---|---|
| `PUSH/LOAD ; POP` | removed |
| `PUSH 0 ; JZ L` / `PUSH k ; JZ L` | `JMP L` / removed |
| `JMP L1` where `L1:` holds `JMP L2` | `JMP L2` (jump threading) |
| `JMP L ; L:` | removed |
| code after `JMP`/`HALT` until next label | removed (unreachable) |
| label that nothing jumps to | removed |

## Running
`./citu prog.citu --run` runs `-O1` and prints how many instructions each level executed. `-O0` runs the 1-to-1 code.
