# Phase 3 – Semantic Analyzer

File: `src/semantic.h`. Input: the AST from the parser. Output: `<name>.symtab` + errors/warnings on stderr.
(Phase 3 also moved the declaration checks out of the parser, so the parser is purely syntactic.)

## Checks
| Check | Kind |
|---|---|
| Variable used / assigned but not declared | error |
| Variable declared twice | error |
| Division by literal `0` | error |
| Number literal larger than int32 max (2147483647) | error |
| Variable read before it is definitely assigned (flow-aware: `if` needs both branches, loop body may run 0 times) | warning |
| Variable declared but never read | warning |

Scope: one global scope (`shuro..khatam` does not create a new scope). Only type: `int32`. A comparison yields int32 `0` or `1`.

## Symbol table (`.symtab`, tab separated)
`index  name  type  declared(line:col)  assigned(yes/no)  used(yes/no)`

## How it works
1. Walk statements in order. `VarDecl` adds a symbol (error if it exists).
2. `Assign` / `Var` look the name up in the table.
3. A set `asg` of definitely-assigned names is carried through the walk; `If` copies it per branch and keeps the intersection, `While` works on a copy.
4. After the walk, unused symbols produce warnings. If there is any error, compilation stops (exit code 2).
