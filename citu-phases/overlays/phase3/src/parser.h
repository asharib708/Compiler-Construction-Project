#pragma once
#include "lexer.h"
#include <algorithm>
#include <memory>
#include <ostream>

// AST node. Every node remembers its source position (for error messages).
struct Node {
    std::string kind, text;
    int line = 0, col = 0;
    std::vector<std::unique_ptr<Node>> kids;
};
using NP = std::unique_ptr<Node>;
inline NP mk(const std::string& k, const std::string& t = "", int line = 0, int col = 0) {
    NP n(new Node); n->kind = k; n->text = t; n->line = line; n->col = col; return n;
}

// Phase 2/3 parser: purely syntactic (semantic checks live in semantic.h)
class Parser {
    std::vector<Token> tk; size_t p = 0;
public:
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
    [[noreturn]] void fail(const std::string& m) const {
        throw CituError("Syntax error at " + std::to_string(peek().line) + ":" + std::to_string(peek().col) + ": " + m);
    }
    Token expect(T t, const char* what) {
        if (peek().type != t) fail(std::string("expected ") + what + " but found '" + found() + "'");
        return take();
    }

    NP stmt() {
        switch (peek().type) {
        case T::INT32: {
            take(); Token id = expect(T::IDENT, "variable name"); expect(T::SEMI, "';'");
            return mk("VarDecl", id.lexeme, id.line, id.col);
        }
        case T::AGAR: {
            Token kw = take(); expect(T::LPAREN, "'('"); NP n = mk("If", "", kw.line, kw.col);
            n->kids.push_back(expr()); expect(T::RPAREN, "')'");
            NP th = mk("Then", "", kw.line, kw.col); th->kids = block(); n->kids.push_back(std::move(th));
            if (peek().type == T::MAGAR) {
                Token m = take(); NP el = mk("Else", "", m.line, m.col);
                if (peek().type == T::SHURO) el->kids = block(); else el->kids.push_back(stmt());
                n->kids.push_back(std::move(el));
            }
            return n;
        }
        case T::JABTAK: {
            Token kw = take(); expect(T::LPAREN, "'('"); NP n = mk("While", "", kw.line, kw.col);
            n->kids.push_back(expr()); expect(T::RPAREN, "')'");
            NP b = mk("Body", "", kw.line, kw.col); b->kids = block(); n->kids.push_back(std::move(b));
            return n;
        }
        case T::LIKHO: {
            Token kw = take(); expect(T::LPAREN, "'('"); NP n = mk("Print", "", kw.line, kw.col);
            n->kids.push_back(expr()); expect(T::RPAREN, "')'"); expect(T::SEMI, "';'");
            return n;
        }
        case T::IDENT:
            if (peek(1).type == T::MEDALO) {
                Token id = take(); take();
                NP n = mk("Assign", id.lexeme, id.line, id.col); n->kids.push_back(expr());
                expect(T::SEMI, "';'");
                return n;
            }
            [[fallthrough]];
        case T::NUMBER: case T::LPAREN: case T::MINUS: {
            NP n = mk("ExprStmt", "", peek().line, peek().col);
            n->kids.push_back(expr()); expect(T::SEMI, "';'");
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
    NP bin(const Token& op, NP l, NP r) {
        NP n = mk("BinOp", op.lexeme, op.line, op.col);
        n->kids.push_back(std::move(l)); n->kids.push_back(std::move(r)); return n;
    }
    NP expr() {
        NP l = additive();
        switch (peek().type) {
            case T::GT: case T::LT: case T::GE: case T::LE: case T::EQ: case T::NE: {
                Token op = take(); NP r = additive(); return bin(op, std::move(l), std::move(r));
            }
            default: return l;
        }
    }
    NP additive() {
        NP l = term();
        while (peek().type == T::PLUS || peek().type == T::MINUS) { Token op = take(); NP r = term(); l = bin(op, std::move(l), std::move(r)); }
        return l;
    }
    NP term() {
        NP l = factor();
        while (peek().type == T::STAR || peek().type == T::SLASH) { Token op = take(); NP r = factor(); l = bin(op, std::move(l), std::move(r)); }
        return l;
    }
    NP factor() {
        if (peek().type == T::NUMBER) { Token t = take(); return mk("Number", t.lexeme, t.line, t.col); }
        if (peek().type == T::IDENT)  { Token t = take(); return mk("Var", t.lexeme, t.line, t.col); }
        if (peek().type == T::MINUS)  { Token t = take(); NP n = mk("Neg", "", t.line, t.col); n->kids.push_back(factor()); return n; }
        if (peek().type == T::LPAREN) { take(); NP e = expr(); expect(T::RPAREN, "')'"); return e; }
        fail("expected expression but found '" + found() + "'");
    }
};
