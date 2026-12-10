// Citu compiler - Phase 4 part 2 (final): lexer, parser, semantic analyzer, 2 code generators, VM
// Usage: ./citu program.citu [-O0|-O1] [--run]
//   writes: .tokens .ast .symtab .asm (1-to-1)  .opt.ast .opt.asm (optimised)
//   --run executes the chosen level (default -O1) and prints the program output on stdout.
//   Compiler messages go to stderr.
#include "optimizer.h"
#include "semantic.h"
#include "vm.h"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    std::string file; int level = 1; bool run = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--run") run = true; else if (a == "-O0") level = 0; else if (a == "-O1") level = 1; else file = a;
    }
    if (file.empty()) { std::cerr << "Usage: citu <file.citu> [-O0|-O1] [--run]\n"; return 1; }
    std::ifstream in(file);
    if (!in) { std::cerr << "Cannot open " << file << "\n"; return 1; }
    std::stringstream ss; ss << in.rdbuf();
    std::string base = file;
    size_t dot = base.rfind('.'); if (dot != std::string::npos) base = base.substr(0, dot);
    try {
        // Phase 1-2: lexer + parser
        auto toks = Lexer(ss.str()).tokenize();
        std::ofstream tf(base + ".tokens");
        for (auto& t : toks) tf << t.line << ":" << t.col << "\t" << tname(t.type) << "\t" << t.lexeme << "\n";
        Parser ps(toks);
        NP ast = ps.parse();
        std::ofstream af(base + ".ast"); Parser::dump(*ast, af);

        // Phase 3: semantic analysis
        Semantic sem;
        bool ok = sem.analyze(*ast);
        std::ofstream sf(base + ".symtab"); sem.dump(sf);
        for (auto& w : sem.warnings()) std::cerr << w << "\n";
        for (auto& e : sem.errors()) std::cerr << e << "\n";
        if (!ok) { std::cerr << sem.errors().size() << " error(s). Compilation stopped.\n"; return 2; }

        // Phase 4.1: 1-to-1 code generation
        auto code0 = CodeGen().generate(*ast);
        std::ofstream c0(base + ".asm"); writeAsm(code0, c0);

        // Phase 4.2: optimise AST, regenerate, peephole
        Optimizer::optimizeAST(*ast);
        std::ofstream of(base + ".opt.ast"); Parser::dump(*ast, of);
        auto code1 = Optimizer::peephole(CodeGen().generate(*ast));
        std::ofstream c1(base + ".opt.asm"); writeAsm(code1, c1);

        std::cerr << "Compiled OK: -O0 = " << countInstr(code0) << " instructions, -O1 = " << countInstr(code1) << " instructions\n";

        if (run) {
            VMResult r = runVM(level == 0 ? code0 : code1, std::cout);
            std::ostringstream sink;
            VMResult other = runVM(level == 0 ? code1 : code0, sink);
            std::cerr << "[run] -O" << level << ": " << r.steps << " instructions executed ("
                      << "-O" << (1 - level) << ": " << other.steps << ")\n";
            if (!r.ok) { std::cerr << "Runtime error: " << r.error << "\n"; return 3; }
        }
    } catch (const CituError& e) { std::cerr << e.what() << "\n"; return 2; }
}
