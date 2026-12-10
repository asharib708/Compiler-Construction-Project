#pragma once
// Phase 4 part 2: slightly optimised code generation.
//  1) AST level: constant folding, algebraic simplification, dead-branch / dead-statement removal
//  2) Assembly level: peephole optimisation
#include "codegen.h"
#include <climits>
#include <cstdint>
#include <map>
#include <set>

class Optimizer {
    static bool num(const Node& n, int32_t& v) {
        if (n.kind != "Number") return false;
        v = (int32_t)std::stoll(n.text); return true;
    }
    static NP mkNum(long long v, const Node& at) {
        return mk("Number", std::to_string((int32_t)(uint32_t)v), at.line, at.col);
    }
    // ---- expressions ----
    static NP fold(NP n) {
        for (auto& k : n->kids) k = fold(std::move(k));
        int32_t a = 0, b = 0;
        if (n->kind == "Neg") {
            if (num(*n->kids[0], a)) return mkNum(-(long long)a, *n);
            if (n->kids[0]->kind == "Neg") return std::move(n->kids[0]->kids[0]);   // --x -> x
            return n;
        }
        if (n->kind != "BinOp") return n;
        const std::string op = n->text;
        bool ca = num(*n->kids[0], a), cb = num(*n->kids[1], b);
        if (ca && cb) {                                                             // constant folding
            if (op == "+") return mkNum((long long)a + b, *n);
            if (op == "-") return mkNum((long long)a - b, *n);
            if (op == "*") return mkNum((long long)a * b, *n);
            if (op == "/" && b != 0) return mkNum((long long)a / b, *n);
            if (op == ">")  return mkNum(a > b, *n);
            if (op == "<")  return mkNum(a < b, *n);
            if (op == ">=") return mkNum(a >= b, *n);
            if (op == "<=") return mkNum(a <= b, *n);
            if (op == "==") return mkNum(a == b, *n);
            if (op == "!=") return mkNum(a != b, *n);
            return n;
        }
        if (op == "+") { if (ca && a == 0) return std::move(n->kids[1]); if (cb && b == 0) return std::move(n->kids[0]); }
        if (op == "-" && cb && b == 0) return std::move(n->kids[0]);
        if (op == "*") {
            if (ca && a == 1) return std::move(n->kids[1]);
            if (cb && b == 1) return std::move(n->kids[0]);
            if ((ca && a == 0) || (cb && b == 0)) return mkNum(0, *n);
        }
        if (op == "/" && cb && b == 1) return std::move(n->kids[0]);
        return n;
    }
    // ---- statements ----
    static std::vector<NP> stmts(std::vector<NP> in) {
        std::vector<NP> out;
        for (auto& s : in) {
            const std::string k = s->kind;
            int32_t c = 0;
            if (k == "Assign" || k == "Print") {
                s->kids[0] = fold(std::move(s->kids[0]));
                out.push_back(std::move(s));
            } else if (k == "ExprStmt") {
                // an expression statement has no side effects -> dead code, drop it
            } else if (k == "If") {
                s->kids[0] = fold(std::move(s->kids[0]));
                for (size_t i = 1; i < s->kids.size(); i++) s->kids[i]->kids = stmts(std::move(s->kids[i]->kids));
                if (num(*s->kids[0], c)) {                                          // condition known at compile time
                    Node* br = c ? s->kids[1].get() : (s->kids.size() > 2 ? s->kids[2].get() : nullptr);
                    if (br) for (auto& x : br->kids) out.push_back(std::move(x));
                } else out.push_back(std::move(s));
            } else if (k == "While") {
                s->kids[0] = fold(std::move(s->kids[0]));
                s->kids[1]->kids = stmts(std::move(s->kids[1]->kids));
                if (num(*s->kids[0], c) && c == 0) { /* loop never runs */ }
                else out.push_back(std::move(s));
            } else out.push_back(std::move(s));
        }
        return out;
    }
    // ---- peephole passes (each returns true if it changed something) ----
    static bool pushPop(std::vector<Instr>& c) {            // PUSH/LOAD then POP ; PUSH k then JZ
        std::vector<Instr> o; bool ch = false;
        for (auto& i : c) {
            if (i.op == Op::POP && !o.empty() && (o.back().op == Op::PUSH || o.back().op == Op::LOAD)) { o.pop_back(); ch = true; continue; }
            if (i.op == Op::JZ && !o.empty() && o.back().op == Op::PUSH) {
                int v = o.back().val; o.pop_back(); ch = true;
                if (v == 0) o.push_back({Op::JMP, 0, i.s});   // always jumps
                continue;                                      // never jumps -> drop
            }
            o.push_back(i);
        }
        c = o; return ch;
    }
    static bool deadCode(std::vector<Instr>& c) {           // code after JMP/HALT until next label
        std::vector<Instr> o; bool dead = false, ch = false;
        for (auto& i : c) {
            if (i.op == Op::LABEL) dead = false;
            if (dead) { ch = true; continue; }
            o.push_back(i);
            if (i.op == Op::JMP || i.op == Op::HALT) dead = true;
        }
        c = o; return ch;
    }
    static bool threadJumps(std::vector<Instr>& c) {        // jump to a label that holds a JMP -> jump straight to the end
        std::map<std::string, size_t> pos;
        for (size_t i = 0; i < c.size(); i++) if (c[i].op == Op::LABEL) pos[c[i].s] = i;
        bool ch = false;
        for (auto& i : c) {
            if (i.op != Op::JMP && i.op != Op::JZ) continue;
            for (int hops = 0; hops < 10; hops++) {
                size_t j = pos[i.s]; while (j < c.size() && c[j].op == Op::LABEL) j++;
                if (j < c.size() && c[j].op == Op::JMP && c[j].s != i.s) { i.s = c[j].s; ch = true; } else break;
            }
        }
        return ch;
    }
    static bool jumpToNext(std::vector<Instr>& c) {         // JMP L directly followed by L:
        std::vector<Instr> o; bool ch = false;
        for (size_t i = 0; i < c.size(); i++) {
            if (c[i].op == Op::JMP) {
                size_t j = i + 1; bool next = false;
                while (j < c.size() && c[j].op == Op::LABEL) { if (c[j].s == c[i].s) next = true; j++; }
                if (next) { ch = true; continue; }
            }
            o.push_back(c[i]);
        }
        c = o; return ch;
    }
    static bool unusedLabels(std::vector<Instr>& c) {
        std::set<std::string> used;
        for (auto& i : c) if (i.op == Op::JMP || i.op == Op::JZ) used.insert(i.s);
        std::vector<Instr> o; bool ch = false;
        for (auto& i : c) { if (i.op == Op::LABEL && !used.count(i.s)) { ch = true; continue; } o.push_back(i); }
        c = o; return ch;
    }
public:
    static void optimizeAST(Node& prog) { prog.kids = stmts(std::move(prog.kids)); }
    static std::vector<Instr> peephole(std::vector<Instr> c) {
        for (int round = 0; round < 50; round++) {
            bool ch = false;
            ch |= pushPop(c); ch |= threadJumps(c); ch |= jumpToNext(c); ch |= deadCode(c); ch |= unusedLabels(c);
            if (!ch) break;
        }
        return c;
    }
};
