#pragma once
#include "lexer.h"
#include <algorithm>
#include <memory>
#include <set>
#include <ostream>

struct Node {
    std::string kind, text;
    std::vector<std::unique_ptr<Node>> kids;
};
using NP = std::unique_ptr<Node>;
inline NP mk(const std::string& k, const std::string& t = "") {
    NP n(new Node); n->kind = k; n->text = t; return n;
}

class Parser {
    std::vector<Token> tk; size_t p = 0;
    std::set<std::string> declared;
public:
    std::vector<std::string> symbols;   // symbol table, in declaration order

    explicit Parser(std::vector<Token> t) : tk(std::move(t)) {}

    NP parse() {
        NP prog = mk("Program");
        while (peek().type != T::END) prog->kids.push_back(stmt());
        return prog;
    }
    static void dump(const Node& n, std::ostream& o, int d = 0) {
        o << std::string(d * 2, ' ') << n.kind;
        if (!n.text.empty()) o << " (" << n.text << ")";
        o << "\n";
        for (auto& k : n.kids) dump(*k, o, d + 1);
    }
private:
    const Token& peek(size_t k = 0) const { return tk[std::min(p + k, tk.size() - 1)]; }
    Token take() { Token t = tk[p]; if (p < tk.size() - 1) p++; return t; }
    std::string found() const { return peek().type == T::END ? "end of file" : peek().lexeme; }
    static std::string at(const Token& t) { return std::to_string(t.line) + ":" + std::to_string(t.col); }
    [[noreturn]] void fail(const std::string& m) const { throw CituError("Syntax error at " + at(peek()) + ": " + m); }
    Token expect(T t, const char* what) {
        if (peek().type != t) fail(std::string("expected ") + what + " but found '" + found() + "'");
        return take();
    }
    void useVar(const Token& t) {
        if (!declared.count(t.lexeme)) throw CituError("Semantic error at " + at(t) + ": variable '" + t.lexeme + "' not declared");
    }

    NP stmt() {
        switch (peek().type) {
        case T::INT32: {
            take(); Token id = expect(T::IDENT, "variable name"); expect(T::SEMI, "';'");
            if (!declared.insert(id.lexeme).second) throw CituError("Semantic error at " + at(id) + ": '" + id.lexeme + "' already declared");
            symbols.push_back(id.lexeme);
            return mk("VarDecl", id.lexeme);
        }
        case T::AGAR: {
            take(); expect(T::LPAREN, "'('"); NP n = mk("If"); n->kids.push_back(expr());
            expect(T::RPAREN, "')'");
            NP th = mk("Then"); th->kids = block(); n->kids.push_back(std::move(th));
            if (peek().type == T::MAGAR) {
                take(); NP el = mk("Else");
                if (peek().type == T::SHURO) el->kids = block(); else el->kids.push_back(stmt());
                n->kids.push_back(std::move(el));
            }
            return n;
        }
        case T::JABTAK: {
            take(); expect(T::LPAREN, "'('"); NP n = mk("While"); n->kids.push_back(expr());
            expect(T::RPAREN, "')'");
            NP b = mk("Body"); b->kids = block(); n->kids.push_back(std::move(b));
            return n;
        }
        case T::LIKHO: {
            take(); expect(T::LPAREN, "'('"); NP n = mk("Print"); n->kids.push_back(expr());
            expect(T::RPAREN, "')'"); expect(T::SEMI, "';'");
            return n;
        }
        case T::IDENT:
            if (peek(1).type == T::MEDALO) {
                Token id = take(); useVar(id); take();
                NP n = mk("Assign", id.lexeme); n->kids.push_back(expr());
                expect(T::SEMI, "';'");
                return n;
            }
            [[fallthrough]];
        case T::NUMBER: case T::LPAREN: case T::MINUS: {
            NP n = mk("ExprStmt"); n->kids.push_back(expr()); expect(T::SEMI, "';'");
            return n;
        }
        default: fail("unexpected '" + found() + "'");
        }
    }
    std::vector<NP> block() {
        expect(T::SHURO, "'shuro'");
        std::vector<NP> v;
        while (peek().type != T::KHATAM) {
            if (peek().type == T::END) fail("missing 'khatam' to close block");
            v.push_back(stmt());
        }
        take();
        return v;
    }
    NP bin(const std::string& op, NP l, NP r) {
        NP n = mk("BinOp", op); n->kids.push_back(std::move(l)); n->kids.push_back(std::move(r)); return n;
    }
    NP expr() {
        NP l = additive();
        switch (peek().type) {
            case T::GT: case T::LT: case T::GE: case T::LE: case T::EQ: case T::NE: {
                std::string op = take().lexeme; return bin(op, std::move(l), additive());
            }
            default: return l;
        }
    }
    NP additive() {
        NP l = term();
        while (peek().type == T::PLUS || peek().type == T::MINUS) { std::string op = take().lexeme; l = bin(op, std::move(l), term()); }
        return l;
    }
    NP term() {
        NP l = factor();
        while (peek().type == T::STAR || peek().type == T::SLASH) { std::string op = take().lexeme; l = bin(op, std::move(l), factor()); }
        return l;
    }
    NP factor() {
        if (peek().type == T::NUMBER) return mk("Number", take().lexeme);
        if (peek().type == T::IDENT) { Token t = take(); useVar(t); return mk("Var", t.lexeme); }
        if (peek().type == T::MINUS) { take(); NP n = mk("Neg"); n->kids.push_back(factor()); return n; }
        if (peek().type == T::LPAREN) { take(); NP e = expr(); expect(T::RPAREN, "')'"); return e; }
        fail("expected expression but found '" + found() + "'");
    }
};
