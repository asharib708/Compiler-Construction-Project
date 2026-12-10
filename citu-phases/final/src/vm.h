#pragma once
// Stack virtual machine that executes the generated assembly.
#include "codegen.h"
#include <cstdint>
#include <map>
#include <stdexcept>

struct VMResult { long long steps = 0; bool ok = true; std::string error; };

inline VMResult runVM(const std::vector<Instr>& code, std::ostream& out, long long limit = 5000000) {
    std::map<std::string, size_t> labels;
    for (size_t i = 0; i < code.size(); i++) if (code[i].op == Op::LABEL) labels[code[i].s] = i;
    std::map<std::string, int32_t> vars;          // all variables start at 0
    std::vector<int32_t> st;
    VMResult r; size_t pc = 0;
    auto pop = [&]() { if (st.empty()) throw std::runtime_error("stack underflow"); int32_t v = st.back(); st.pop_back(); return v; };
    auto w = [](long long v) { return (int32_t)(uint32_t)v; };   // int32 wrap-around
    try {
        while (pc < code.size()) {
            const Instr& in = code[pc];
            if (in.op == Op::LABEL) { pc++; continue; }          // labels cost nothing
            if (++r.steps > limit) throw std::runtime_error("execution limit exceeded (infinite loop?)");
            switch (in.op) {
                case Op::PUSH:  st.push_back(in.val); break;
                case Op::LOAD:  st.push_back(vars[in.s]); break;
                case Op::STORE: vars[in.s] = pop(); break;
                case Op::POP:   pop(); break;
                case Op::NEG:   st.push_back(w(-(long long)pop())); break;
                case Op::PRINT: out << pop() << "\n"; break;
                case Op::JMP:   pc = labels.at(in.s); continue;
                case Op::JZ:    if (pop() == 0) { pc = labels.at(in.s); continue; } break;
                case Op::HALT:  return r;
                default: {      // binary operators
                    int32_t b = pop(), a = pop();
                    switch (in.op) {
                        case Op::ADD: st.push_back(w((long long)a + b)); break;
                        case Op::SUB: st.push_back(w((long long)a - b)); break;
                        case Op::MUL: st.push_back(w((long long)a * b)); break;
                        case Op::DIV: if (b == 0) throw std::runtime_error("division by zero");
                                      st.push_back(w((long long)a / b)); break;
                        case Op::GT: st.push_back(a > b);  break;
                        case Op::LT: st.push_back(a < b);  break;
                        case Op::GE: st.push_back(a >= b); break;
                        case Op::LE: st.push_back(a <= b); break;
                        case Op::EQ: st.push_back(a == b); break;
                        case Op::NE: st.push_back(a != b); break;
                        default: break;
                    }
                }
            }
            pc++;
        }
    } catch (const std::exception& e) { r.ok = false; r.error = e.what(); }
    return r;
}
