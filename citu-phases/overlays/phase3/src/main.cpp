// Citu compiler - Phase 3 (Lexer + Parser + Semantic Analyzer)
// Usage: ./citu program.citu  ->  program.tokens, program.ast, program.symtab
#include "semantic.h"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "Usage: citu <file.citu>\n"; return 1; }
    std::ifstream in(argv[1]);
    if (!in) { std::cerr << "Cannot open " << argv[1] << "\n"; return 1; }
    std::stringstream ss; ss << in.rdbuf();
    std::string base = argv[1];
    size_t dot = base.rfind('.'); if (dot != std::string::npos) base = base.substr(0, dot);
    try {
        auto toks = Lexer(ss.str()).tokenize();
        std::ofstream tf(base + ".tokens");
        for (auto& t : toks) tf << t.line << ":" << t.col << "\t" << tname(t.type) << "\t" << t.lexeme << "\n";

        Parser ps(toks);
        NP ast = ps.parse();
        std::ofstream af(base + ".ast"); Parser::dump(*ast, af);

        Semantic sem;
        bool ok = sem.analyze(*ast);
        std::ofstream sf(base + ".symtab"); sem.dump(sf);
        for (auto& w : sem.warnings()) std::cerr << w << "\n";
        for (auto& e : sem.errors()) std::cerr << e << "\n";
        if (!ok) { std::cerr << sem.errors().size() << " error(s). Compilation stopped.\n"; return 2; }
        std::cerr << "Semantic analysis OK (" << sem.warnings().size() << " warning(s))\n";
    } catch (const CituError& e) { std::cerr << e.what() << "\n"; return 2; }
}
