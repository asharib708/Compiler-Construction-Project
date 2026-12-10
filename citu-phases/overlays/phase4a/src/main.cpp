// Citu compiler - Phase 4 part 1 (1-to-1 code generation + VM)
// Usage: ./citu program.citu [--run]
//   -> .tokens .ast .symtab .asm
#include "semantic.h"
#include "vm.h"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    std::string file; bool run = false;
    for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--run") run = true; else file = a; }
    if (file.empty()) { std::cerr << "Usage: citu <file.citu> [--run]\n"; return 1; }
    std::ifstream in(file);
    if (!in) { std::cerr << "Cannot open " << file << "\n"; return 1; }
    std::stringstream ss; ss << in.rdbuf();
    std::string base = file;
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

        auto code = CodeGen().generate(*ast);
        std::ofstream cf(base + ".asm"); writeAsm(code, cf);
        std::cerr << "Compiled OK: " << countInstr(code) << " instructions\n";

        if (run) {
            VMResult r = runVM(code, std::cout);
            std::cerr << "[run] executed " << r.steps << " instructions\n";
            if (!r.ok) { std::cerr << "Runtime error: " << r.error << "\n"; return 3; }
        }
    } catch (const CituError& e) { std::cerr << e.what() << "\n"; return 2; }
}
