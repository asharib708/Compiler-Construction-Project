#pragma once
// Phase 4 part 1: one-to-one code generation to a stack-machine assembly.
#include "parser.h"
#include <algorithm>
#include <ostream>

enum class Op { PUSH, LOAD, STORE, POP, ADD, SUB, MUL, DIV, NEG,
                GT, LT, GE, LE, EQ, NE, JMP, JZ, PRINT, HALT, LABEL };

struct Instr { Op op; int val = 0; std::string s; };   // val: PUSH operand, s: variable or label name

inline const char* opname(Op o) {
    static const char* n[] = {"PUSH","LOAD","STORE","POP","ADD","SUB","MUL","DIV","NEG",
        "GT","LT","GE","LE","EQ","NE","JMP","JZ","PRINT","HALT","LABEL"};
    return n[(int)o];
}
inline std::string instrText(const Instr& i) {
    switch (i.op) {
        case Op::LABEL: return i.s + ":";
        case Op::PUSH:  return std::string("    PUSH ") + std::to_string(i.val);
        case Op::LOAD: case Op::STORE: case Op::JMP: case Op::JZ: return std::string("    ") + opname(i.op) + " " + i.s;
        default: return std::string("    ") + opname(i.op);
    }
}
inline void writeAsm(const std::vector<Instr>& c, std::ostream& o) { for (auto& i : c) o << instrText(i) << "\n"; }
inline size_t countInstr(const std::vector<Instr>& c) {
    return std::count_if(c.begin(), c.end(), [](const Instr& i) { return i.op != Op::LABEL; });
}

class CodeGen {
    std::vector<Instr> code; int nl = 0;
    std::string newLabel() { return "L" + std::to_string(nl++); }
    void emit(Op o, int v = 0, const std::string& s = "") { code.push_back({o, v, s}); }
    void label(const std::string& l) { emit(Op::LABEL, 0, l); }

    void stmts(const std::vector<NP>& v) { for (auto& s : v) stmt(*s); }
    void stmt(const Node& n) {
        const std::string& k = n.kind;
        if (k == "VarDecl") return;                              // variables are created on first STORE/LOAD
        if (k == "Assign")  { expr(*n.kids[0]); emit(Op::STORE, 0, n.text); }
        else if (k == "Print")    { expr(*n.kids[0]); emit(Op::PRINT); }
        else if (k == "ExprStmt") { expr(*n.kids[0]); emit(Op::POP); }
        else if (k == "If") {
            bool hasElse = n.kids.size() > 2;
            std::string lElse = newLabel(), lEnd = hasElse ? newLabel() : lElse;
            expr(*n.kids[0]); emit(Op::JZ, 0, lElse);
            stmts(n.kids[1]->kids);
            if (hasElse) { emit(Op::JMP, 0, lEnd); label(lElse); stmts(n.kids[2]->kids); }
            label(lEnd);
        } else if (k == "While") {
            std::string lStart = newLabel(), lEnd = newLabel();
            label(lStart); expr(*n.kids[0]); emit(Op::JZ, 0, lEnd);
            stmts(n.kids[1]->kids);
            emit(Op::JMP, 0, lStart); label(lEnd);
        }
    }
    void expr(const Node& n) {
        const std::string& k = n.kind;
        if (k == "Number") emit(Op::PUSH, std::stoi(n.text));
        else if (k == "Var") emit(Op::LOAD, 0, n.text);
        else if (k == "Neg") { expr(*n.kids[0]); emit(Op::NEG); }
        else if (k == "BinOp") {
            expr(*n.kids[0]); expr(*n.kids[1]);
            const std::string& o = n.text;
            emit(o == "+" ? Op::ADD : o == "-" ? Op::SUB : o == "*" ? Op::MUL : o == "/" ? Op::DIV :
                 o == ">" ? Op::GT : o == "<" ? Op::LT : o == ">=" ? Op::GE : o == "<=" ? Op::LE :
                 o == "==" ? Op::EQ : Op::NE);
        }
    }
public:
    std::vector<Instr> generate(const Node& prog) {
        code.clear(); nl = 0;
        stmts(prog.kids);
        emit(Op::HALT);
        return code;
    }
};
