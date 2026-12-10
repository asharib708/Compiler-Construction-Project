// Citu compiler - Phase 2 (Lexer + Parser)
// Usage: ./citu program.citu   ->  program.tokens, program.ast, program.symtab
#include "parser.h"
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
        std::ofstream sf(base + ".symtab");
        for (size_t i = 0; i < ps.symbols.size(); i++) sf << i << "\t" << ps.symbols[i] << "\tint32\n";
        std::cout << "OK: wrote " << base << ".tokens, " << base << ".ast, " << base << ".symtab\n";
    } catch (const CituError& e) { std::cerr << e.what() << "\n"; return 2; }
}
