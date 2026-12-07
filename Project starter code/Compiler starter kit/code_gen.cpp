/* Reda Benhaimoud | CSC-4510 | PAL generation: variable addresses, stack expressions,
 * branches with patched absolute PAL labels, and safe output suppression on errors.
 * The existing recursive-descent parser remains the authority for semantic validity.
 */
#include "code_gen.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
using namespace std;

namespace {
struct unsupported_feature : runtime_error { using runtime_error::runtime_error; };
}
code_gen::code_gen(const string& source, id_table* symbols, error_handler* errors)
    : scan(source, symbols, errors) {}
void code_gen::next() { tok = *scan.get_token(); }
bool code_gen::is(S s) const { return const_cast<token&>(tok).get_sym() == s; }
void code_gen::unsupported(const string& why) { throw unsupported_feature(why); }
void code_gen::take(S s) {
    if (!is(s)) unsupported("Unexpected token in code generation near line " + to_string(tok.get_line_number()));
    next();
}
string code_gen::canonical(string s) {transform(s.begin(), s.end(), s.begin(), [](unsigned char c){return toupper(c);});return s;}
string code_gen::identifier() {if(!is(S::identifier))unsupported("Identifier expected");string s=canonical(tok.get_identifier_value());next();return s;}
int code_gen::emit(const string& op,const string& operand) {code.push_back({op,0,operand});return (int)code.size();}
int code_gen::emit(const string& op,int operand) {return emit(op,to_string(operand));}
void code_gen::patch(int index,int target) {code.at(index-1).operand=to_string(target);}
bool code_gen::generate(const string& output,string& reason) {
    try {
        next();
        program();
        if(!is(S::end_of_program))unsupported("Trailing Lille code after program");
        ofstream file(output,ios::trunc);
        if(!file) {reason="Unable to open PAL output file: "+output;return false;}
        for (const auto& i:code) file << left << setw(4) << i.op << "  " << i.level << "  " << i.operand << '\n';
        file.close();
        return true;
    } catch(const unsupported_feature& e) {reason=e.what();return false;}
      catch(const exception& e) {reason=string("Code-generation error: ")+e.what();return false;}
}
void code_gen::program() {
    take(S::program_sym);identifier();take(S::is_sym);
    // PAL main frame: globals start at displacement zero. Address 1 starts execution.
    int reserve=emit("INC",0);
    declarations();
    take(S::begin_sym);statements();take(S::end_sym);
    if(is(S::identifier))identifier();
    take(S::semicolon_sym);emit("JMP",0);
    patch(reserve,slots); // Includes temporary FOR loop cells allocated after declarations.
}
void code_gen::declarations() {
    while(is(S::identifier)||is(S::procedure_sym)||is(S::function_sym)) {
        if(!is(S::identifier))unsupported("Nested procedures/functions are not yet supported by PAL generation");
        vector<string> names{identifier()};
        while(is(S::comma_sym)){next();names.push_back(identifier());}
        take(S::colon_sym);
        if(is(S::constant_sym)) unsupported("Constant declarations are not yet supported by PAL generation");
        S t=tok.get_sym();
        if(t!=S::integer_sym && t!=S::real_sym && t!=S::string_sym && t!=S::boolean_sym)
            unsupported("Only primitive variable declarations are supported");
        next();
        if(is(S::becomes_sym))unsupported("Initialized declarations are not supported by PAL generation");
        take(S::semicolon_sym);
        for (auto& n:names) {
            if(bindings.count(n))unsupported("Duplicate variable in code generation");
            bindings.emplace(n, Binding{slots++,t,false});
        }
    }
}
void code_gen::statements() {
    while(!is(S::end_sym) && !is(S::else_sym) && !is(S::elsif_sym) && !is(S::end_of_program)) {
        statement();take(S::semicolon_sym);
    }
}
void code_gen::statement() {
    if(is(S::identifier)) {
        string n=identifier(); auto b=bindings.find(n);
        if(b==bindings.end())unsupported("Calls and non-global variables are not supported: "+n);
        take(S::becomes_sym);expression();emit("STO",b->second.address);
    } else if(is(S::read_sym)) {
        next();bool wrapped=is(S::left_paren_sym);if(wrapped)next();
        do {
            string n=identifier();auto b=bindings.find(n);
            if(b==bindings.end())unsupported("Unknown READ target: "+n);
            if(b->second.type==S::integer_sym)emit("RDI",b->second.address);
            else if(b->second.type==S::real_sym)emit("RDR",b->second.address);
            else unsupported("PAL READ target must be integer or real");
            if(!is(S::comma_sym)) break;
            next();
        }while(true);
        if(wrapped)take(S::right_paren_sym);
    } else if(is(S::write_sym)||is(S::writeln_sym)) {
        bool newline=is(S::writeln_sym);next();output_statement(newline);
    } else if(is(S::if_sym))if_statement();
    else if(is(S::while_sym))while_statement();
    else if(is(S::for_sym))for_statement();
    else if(is(S::loop_sym))generic_loop();
    else if(is(S::exit_sym))exit_statement();
    else if(is(S::null_sym))next();
    else unsupported("Statement type not yet implemented (RETURN or user-defined call)");
}
void code_gen::output_statement(bool newline) {
    bool wrapped=is(S::left_paren_sym);if(wrapped)next();
    bool has_expr=!(is(S::semicolon_sym)||(wrapped&&is(S::right_paren_sym)));
    if(has_expr) {
        do {expression();emit("OPR",20);if(!is(S::comma_sym)) break;
            next();}while(true);
    } else if(!newline)unsupported("WRITE requires an expression");
    if(wrapped)take(S::right_paren_sym);
    if(newline)emit("OPR",21);
}
void code_gen::if_statement(){
    take(S::if_sym);
    vector<int> end_jumps;
    while (true) {
        expression();
        take(S::then_sym);
        int false_jump = emit("JIF", 0);
        emit("OPR", 24); // True condition stays on stack after JIF: discard it.
        statements();
        end_jumps.push_back(emit("JMP", 0));
        patch(false_jump, (int)code.size() + 1);
        emit("OPR", 24); // False condition also stays on stack after JIF.
        if(is(S::elsif_sym)) {next();continue;}
        if(is(S::else_sym)) {next();statements();}
        break;
    }
    take(S::end_sym);take(S::if_sym);
    for(int address:end_jumps)patch(address,(int)code.size()+1);
}
void code_gen::while_statement(){
    take(S::while_sym);
    int start=(int)code.size()+1;
    expression();int exit=emit("JIF",0);
    emit("OPR",24); // Pop true condition before body.
    loop_exits.emplace_back();
    take(S::loop_sym);statements();take(S::end_sym);take(S::loop_sym);
    emit("JMP",start);
    patch(exit,(int)code.size()+1);
    emit("OPR",24); // Pop false condition before following statements.
    close_loop();
}
void code_gen::close_loop(){
    auto exits=std::move(loop_exits.back()); loop_exits.pop_back();
    for(int at:exits)patch(at,(int)code.size()+1);
}
void code_gen::for_statement(){
    take(S::for_sym);
    string loop_name=identifier();take(S::in_sym);
    bool descending=is(S::reverse_sym);if(descending)next();
    int counter=slots++, other_bound=slots++;
    // Evaluate both endpoints only once. REVERSE starts at the high endpoint.
    expression();take(S::range_sym);emit("STO",descending?other_bound:counter);
    expression();emit("STO",descending?counter:other_bound);
    auto old=bindings.find(loop_name);
    bool shadowed=old!=bindings.end();Binding previous{};
    if(shadowed)previous=old->second;
    bindings[loop_name]={counter,S::integer_sym,true};
    int start=(int)code.size()+1;
    emit("LDV",counter);emit("LDV",other_bound);
    emit("OPR",descending?13:15); // >= for reverse, <= otherwise.
    int exit=emit("JIF",0);emit("OPR",24);
    loop_exits.emplace_back();
    take(S::loop_sym);statements();take(S::end_sym);take(S::loop_sym);
    emit("LDV",counter);emit("LCI",1);emit("OPR",descending?4:3);
    emit("STO",counter);emit("JMP",start);
    patch(exit,(int)code.size()+1);emit("OPR",24);
    close_loop();
    if(shadowed)bindings[loop_name]=previous;
    else bindings.erase(loop_name);
}
void code_gen::generic_loop(){
    take(S::loop_sym);int start=(int)code.size()+1;
    loop_exits.emplace_back();
    statements();take(S::end_sym);take(S::loop_sym);
    emit("JMP",start);close_loop();
}
void code_gen::exit_statement(){
    take(S::exit_sym);
    if(loop_exits.empty())unsupported("EXIT outside loop");
    if(is(S::when_sym)){
        next();expression();
        int skip=emit("JIF",0);emit("OPR",24);
        loop_exits.back().push_back(emit("JMP",0));
        patch(skip,(int)code.size()+1);emit("OPR",24);
    }else loop_exits.back().push_back(emit("JMP",0));
}
void code_gen::expression(){comparison();}
void code_gen::comparison(){
    conjunction();
    S op=tok.get_sym();int code_num=0;
    switch(op){case S::equals_sym:code_num=10;break;case S::not_equals_sym:code_num=11;break;
        case S::less_than_sym:code_num=12;break;case S::greater_or_equal_sym:code_num=13;break;
        case S::greater_than_sym:code_num=14;break;case S::less_or_equal_sym:code_num=15;break;
        default:break;}
    if(code_num){next();conjunction();emit("OPR",code_num);}
    if(is(S::in_sym))unsupported("IN ranges are not yet supported by PAL generation");
}
void code_gen::conjunction(){
    additive();
    while(is(S::ampersand_sym)){next();additive();emit("OPR",8);}
}
void code_gen::additive(){
    multiplicative();
    while(is(S::plus_sym)||is(S::minus_sym)||is(S::or_sym)) {
        S op=tok.get_sym();next();multiplicative();emit("OPR",op==S::plus_sym?3:op==S::minus_sym?4:30);
    }
}
void code_gen::multiplicative(){
    unary();
    while(is(S::asterisk_sym)||is(S::slash_sym)||is(S::and_sym)) {
        S op=tok.get_sym();next();unary();emit("OPR",op==S::asterisk_sym?5:op==S::slash_sym?6:29);
    }
}
void code_gen::unary(){
    if(is(S::plus_sym)){next();unary();return;}
    if(is(S::minus_sym)){next();unary();emit("OPR",2);return;}
    if(is(S::not_sym)){next();unary();emit("OPR",16);return;}
    if(is(S::odd_sym)){next();unary();emit("OPR",9);return;}
    atom();
    if(is(S::power_sym)){next();unary();emit("OPR",7);}
}
void code_gen::atom(){
    if(is(S::integer)){int v=tok.get_integer_value();next();emit("LCI",v);}
    else if(is(S::real_num)){ostringstream os;os<<setprecision(9)<<tok.get_real_value();next();emit("LCR",os.str());}
    else if(is(S::strng)){
        string v=tok.get_string_value();next();
        // PAL encloses strings in single quotes. Literal apostrophes require
        // dedicated escaping support, so reject them rather than writing broken PAL.
        if(v.find('\'')!=string::npos)unsupported("String containing apostrophe not supported by PAL generation");
        emit("LCS","'"+v+"'");
    }
    else if(is(S::true_sym)){next();emit("OPR",17);}
    else if(is(S::false_sym)){next();emit("OPR",18);}
    else if(is(S::left_paren_sym)){next();expression();take(S::right_paren_sym);}
    else if(is(S::identifier)){
        string n=identifier();
        if(is(S::left_paren_sym)){
            // Lille predefined conversion functions translate to PAL's OPR 25..28.
            int op=n=="INT2REAL"?25:n=="REAL2INT"?26:n=="INT2STRING"?27:n=="REAL2STRING"?28:0;
            if(!op)unsupported("User-defined function calls not yet supported by PAL generation");
            next();expression();take(S::right_paren_sym);emit("OPR",op);
        } else {
            auto it=bindings.find(n);
            if(it==bindings.end())unsupported("Only declared global variables are supported: "+n);
            emit("LDV",it->second.address);
        }
    }else unsupported("Expression construct not yet supported by PAL generation");
}
