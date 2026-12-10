#pragma once
// Phase 3: Semantic analyzer.
// Walks the AST once, builds the symbol table and reports errors / warnings.
#include "parser.h"
#include <map>
#include <ostream>
#include <set>

struct Symbol {
    std::string name, type = "int32";
    int line = 0, col = 0;
    bool used = false;       // read somewhere
    bool assigned = false;   // assigned somewhere
};

class Semantic {
    using Set = std::set<std::string>;
    std::map<std::string, size_t> idx;
    std::vector<std::string> errs, warns;

    static std::string at(const Node& n) { return std::to_string(n.line) + ":" + std::to_string(n.col); }
    void err(const Node& n, const std::string& m) { errs.push_back("Semantic error at " + at(n) + ": " + m); }
    void warn(const Node& n, const std::string& m) { warns.push_back("Warning at " + at(n) + ": " + m); }

    void stmts(const std::vector<NP>& v, Set& asg) { for (auto& s : v) stmt(*s, asg); }

    void stmt(const Node& n, Set& asg) {
        const std::string& k = n.kind;
        if (k == "VarDecl") {
            if (idx.count(n.text)) { err(n, "variable '" + n.text + "' is already declared"); return; }
            idx[n.text] = symbols.size();
            Symbol s; s.name = n.text; s.line = n.line; s.col = n.col;
            symbols.push_back(s);
        } else if (k == "Assign") {
            expr(*n.kids[0], asg);
            auto it = idx.find(n.text);
            if (it == idx.end()) err(n, "variable '" + n.text + "' is not declared");
            else { symbols[it->second].assigned = true; asg.insert(n.text); }
        } else if (k == "Print" || k == "ExprStmt") {
            expr(*n.kids[0], asg);
        } else if (k == "If") {
            expr(*n.kids[0], asg);
            Set a1 = asg; stmts(n.kids[1]->kids, a1);
            if (n.kids.size() > 2) {
                Set a2 = asg; stmts(n.kids[2]->kids, a2);
                Set both;                       // definitely assigned = assigned on BOTH paths
                for (auto& x : a1) if (a2.count(x)) both.insert(x);
                asg = both;
            }                                    // no else: nothing new is definitely assigned
        } else if (k == "While") {
            expr(*n.kids[0], asg);
            Set a = asg; stmts(n.kids[1]->kids, a);   // body may run zero times
        }
    }

    void expr(const Node& n, Set& asg) {
        const std::string& k = n.kind;
        if (k == "Number") {
            if (n.text.size() > 10 || std::stoll(n.text) > 2147483647LL)
                err(n, "number " + n.text + " does not fit in int32");
        } else if (k == "Var") {
            auto it = idx.find(n.text);
            if (it == idx.end()) { err(n, "variable '" + n.text + "' is not declared"); return; }
            symbols[it->second].used = true;
            if (!asg.count(n.text))
                warn(n, "variable '" + n.text + "' may be used before it is assigned (it defaults to 0)");
        } else if (k == "Neg") {
            expr(*n.kids[0], asg);
        } else if (k == "BinOp") {
            expr(*n.kids[0], asg); expr(*n.kids[1], asg);
            if (n.text == "/" && n.kids[1]->kind == "Number" && std::stoll(n.kids[1]->text) == 0)
                err(n, "division by zero");
        }
    }

public:
    std::vector<Symbol> symbols;                       // the symbol table
    const std::vector<std::string>& errors() const { return errs; }
    const std::vector<std::string>& warnings() const { return warns; }

    bool analyze(const Node& prog) {
        Set asg; stmts(prog.kids, asg);
        for (auto& s : symbols)
            if (!s.used) warns.push_back("Warning at " + std::to_string(s.line) + ":" + std::to_string(s.col) +
                                         ": variable '" + s.name + "' is declared but never read");
        return errs.empty();
    }
    void dump(std::ostream& o) const {
        o << "# index\tname\ttype\tdeclared\tassigned\tused\n";
        for (size_t i = 0; i < symbols.size(); i++) {
            auto& s = symbols[i];
            o << i << "\t" << s.name << "\t" << s.type << "\t" << s.line << ":" << s.col << "\t"
              << (s.assigned ? "yes" : "no") << "\t" << (s.used ? "yes" : "no") << "\n";
        }
    }
};
