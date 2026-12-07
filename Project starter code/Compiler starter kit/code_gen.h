/* Reda Benhaimoud | CSC-4510 | PAL code generator for validated Lille programs.
 * Uses a second scanner pass after the existing semantic parser succeeds.
 * Unsupported constructs are reported explicitly; no misleading PAL output is created.
 */
#ifndef LILLE_CODE_GEN_H
#define LILLE_CODE_GEN_H
#include "scanner.h"
#include "id_table.h"
#include "error_handler.h"
#include <map>
#include <string>
#include <vector>

class code_gen {
public:
    code_gen(const std::string& source, id_table* symbols, error_handler* errors);
    // Returns false for a valid program outside the documented generator subset.
    bool generate(const std::string& output, std::string& reason);
private:
    using S = symbol::symbol_type;
    struct Binding { int address; S type; bool constant; };
    struct Instruction { std::string op; int level; std::string operand; };
    scanner scan;
    token tok;
    std::map<std::string, Binding> bindings;
    std::vector<Instruction> code;
    int slots = 0;
    std::vector<std::vector<int>> loop_exits;
    std::string failure;
    void next();
    bool is(S s) const;
    void take(S s);
    void unsupported(const std::string& explanation);
    std::string identifier();
    int emit(const std::string& op, const std::string& operand);
    int emit(const std::string& op, int operand);
    void patch(int index, int target);
    void program();
    void declarations();
    void statements();
    void statement();
    void if_statement();
    void while_statement();
    void for_statement();
    void generic_loop();
    void exit_statement();
    void close_loop();
    void output_statement(bool newline);
    void expression();
    void conjunction();
    void comparison();
    void additive();
    void multiplicative();
    void unary();
    void atom();
    static std::string canonical(std::string text);
};
#endif
