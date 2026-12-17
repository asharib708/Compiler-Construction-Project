# Citu Compiler – Phase 1 & 2 Document

## 1. Example Programs
See `examples/`:
- `ex1_arithmetic.citu` – declarations, assignment, arithmetic, comparison, print
- `ex2_ifelse.citu` – if / else
- `ex3_while.citu` – while loop with nested if / else

```
// ex1
int32 a;  int32 b;  int32 x;
a medalo 4;
b medalo 3;
x medalo a + 5 * b;
likho(x);
x > 10;
```
```
// ex2
int32 x;
x medalo 15;
agar (x > 10) shuro
    likho(x);
khatam
magar
    likho(0);
```
```
// ex3
int32 n;
n medalo 5;
jabtak (n > 0) shuro
    likho(n);
    agar (n == 3) shuro  likho(100);  khatam
    magar shuro          likho(0);    khatam
    n medalo n - 1;
khatam
```

## 2. Citu Language Grammar

### 2.1 Lexical rules (tokens)
| Token | Pattern |
|---|---|
| Keywords | `int32` `medalo` `agar` `shuro` `khatam` `magar` `jabtak` `likho` |
| IDENT | `[A-Za-z_][A-Za-z0-9_]*` (not a keyword) |
| NUMBER | `[0-9]+` |
| Arithmetic | `+  -  *  /` |
| Comparison | `>  <  >=  <=  ==  !=` |
| Punctuation | `(  )  ;` |
| Whitespace | space, tab, newline – ignored |
| Comment | `// ...` to end of line – ignored |

Keyword meaning: `int32` = type, `medalo` = assign (`=`), `agar` = if, `shuro` = begin `{`, `khatam` = end `}`, `magar` = else, `jabtak` = while, `likho` = print.

### 2.2 Syntax rules (EBNF)
```
program     → statement* EOF
statement   → declaration | assignment | ifStmt | whileStmt | printStmt | exprStmt
declaration → "int32" IDENT ";"
assignment  → IDENT "medalo" expr ";"
ifStmt      → "agar" "(" expr ")" block [ "magar" ( block | statement ) ]
whileStmt   → "jabtak" "(" expr ")" block
printStmt   → "likho" "(" expr ")" ";"
exprStmt    → expr ";"
block       → "shuro" statement* "khatam"
expr        → additive [ compOp additive ]
compOp      → ">" | "<" | ">=" | "<=" | "==" | "!="
additive    → term ( ("+" | "-") term )*
term        → factor ( ("*" | "/") factor )*
factor      → NUMBER | IDENT | "(" expr ")" | "-" factor
```
Precedence (high→low): unary `-`, `* /`, `+ -`, comparison.
Semantic rules: a variable must be declared before use; no redeclaration.

## 3. Data Structures
| Structure | Definition | Purpose |
|---|---|---|
| `Token` | `{ T type; string lexeme; int line, col; }` | One lexical unit |
| Token list | `vector<Token>` | Lexer output, parser input |
| `Node` (AST) | `{ string kind; string text; vector<unique_ptr<Node>> kids; }` | Tree node. Kinds: Program, VarDecl, Assign, ExprStmt, If, Then, Else, While, Body, Print, BinOp, Neg, Number, Var |
| Symbol table | `vector<string>` (order) + `set<string>` (lookup) | Declared variables (all `int32`) |
| `CituError` | exception with message `line:col` | Lexical / syntax / semantic errors |

## 4. Intermediate File Format
Each stage writes a text file named after the source file.

**Lexer → `<name>.tokens`** – one token per line, tab separated:
```
<line>:<col>  <TOKEN_TYPE>  <lexeme>
2:1	INT32	int32
2:7	IDENT	a
```
Last line is always `END`.

**Parser → `<name>.ast`** – indented tree, 2 spaces per level, `Kind (text)`:
```
Program
  VarDecl (n)
  Assign (n)
    Number (5)
```

**Parser → `<name>.symtab`** – tab separated: `<index>  <name>  <type>`
```
0	n	int32
```

## 5. Git Repository
- Student ID: BSCS23038
- Repo URL: <PASTE YOUR REPO URL HERE>
- Access given to: umarsuleman@gmail.com, mscs24052@itu.edu.pk
