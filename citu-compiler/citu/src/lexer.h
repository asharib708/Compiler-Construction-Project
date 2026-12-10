#pragma once
#include <string>
#include <vector>
#include <map>
#include <cctype>
#include <stdexcept>

enum class T { INT32, MEDALO, AGAR, SHURO, KHATAM, MAGAR, JABTAK, LIKHO,
               IDENT, NUMBER, PLUS, MINUS, STAR, SLASH,
               GT, LT, GE, LE, EQ, NE, LPAREN, RPAREN, SEMI, END };

inline const char* tname(T t) {
    static const char* n[] = {"INT32","MEDALO","AGAR","SHURO","KHATAM","MAGAR","JABTAK","LIKHO",
        "IDENT","NUMBER","PLUS","MINUS","STAR","SLASH","GT","LT","GE","LE","EQ","NE",
        "LPAREN","RPAREN","SEMI","END"};
    return n[(int)t];
}

struct Token { T type; std::string lexeme; int line, col; };
struct CituError : std::runtime_error { using std::runtime_error::runtime_error; };

class Lexer {
    std::string s; size_t i = 0; int line = 1, col = 1;
    char cur() const { return i < s.size() ? s[i] : '\0'; }
    char nxt() const { return i + 1 < s.size() ? s[i + 1] : '\0'; }
    void adv() { if (cur() == '\n') { line++; col = 1; } else col++; i++; }
    static std::string pos(int l, int c) { return std::to_string(l) + ":" + std::to_string(c); }
public:
    explicit Lexer(std::string src) : s(std::move(src)) {}
    std::vector<Token> tokenize() {
        static const std::map<std::string, T> kw = {
            {"int32",T::INT32},{"medalo",T::MEDALO},{"agar",T::AGAR},{"shuro",T::SHURO},
            {"khatam",T::KHATAM},{"magar",T::MAGAR},{"jabtak",T::JABTAK},{"likho",T::LIKHO}};
        std::vector<Token> out;
        while (true) {
            while (isspace((unsigned char)cur())) adv();
            if (cur() == '/' && nxt() == '/') { while (cur() && cur() != '\n') adv(); continue; }
            if (!cur()) break;
            int l = line, c = col; char ch = cur();
            if (isalpha((unsigned char)ch) || ch == '_') {
                std::string w;
                while (isalnum((unsigned char)cur()) || cur() == '_') { w += cur(); adv(); }
                auto it = kw.find(w);
                out.push_back({it == kw.end() ? T::IDENT : it->second, w, l, c});
            } else if (isdigit((unsigned char)ch)) {
                std::string w;
                while (isdigit((unsigned char)cur())) { w += cur(); adv(); }
                if (isalpha((unsigned char)cur()))
                    throw CituError("Lexical error at " + pos(l, c) + ": invalid number '" + w + cur() + "'");
                out.push_back({T::NUMBER, w, l, c});
            } else {
                T t; std::string lx(1, ch);
                switch (ch) {
                    case '+': t = T::PLUS; break;   case '-': t = T::MINUS; break;
                    case '*': t = T::STAR; break;   case '/': t = T::SLASH; break;
                    case '(': t = T::LPAREN; break; case ')': t = T::RPAREN; break;
                    case ';': t = T::SEMI; break;
                    case '>': if (nxt() == '=') { t = T::GE; lx = ">="; adv(); } else t = T::GT; break;
                    case '<': if (nxt() == '=') { t = T::LE; lx = "<="; adv(); } else t = T::LT; break;
                    case '=': if (nxt() == '=') { t = T::EQ; lx = "=="; adv(); break; }
                              throw CituError("Lexical error at " + pos(l, c) + ": use 'medalo' for assignment, '==' for equality");
                    case '!': if (nxt() == '=') { t = T::NE; lx = "!="; adv(); break; }
                              throw CituError("Lexical error at " + pos(l, c) + ": unexpected '!'");
                    default: throw CituError("Lexical error at " + pos(l, c) + ": unexpected '" + std::string(1, ch) + "'");
                }
                adv();
                out.push_back({t, lx, l, c});
            }
        }
        out.push_back({T::END, "", line, col});
        return out;
    }
};
