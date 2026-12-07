#include "lexer.h"
#include <stdio.h>
#include <cstdlib>
#include <string>

LexicalAnalyzer lexer;

#define peek1 lexer.peek(1).token_type
#define peek2 lexer.peek(2).token_type

enum VarType { T_INT, T_REAL, T_BOOL, T_STR, T_ERR };

struct Declaration {
    std::string name;
    VarType type;
    int line;
    bool used;
};

struct Reference {
    std::string name;
    int ref_line;
    int decl_line;
};

struct Uninitialized {
    std::string name;
    int line;
};

std::vector<Declaration> all_declarations;
std::vector<std::vector<int>> scopes_stack;
std::vector<Reference> all_references;
std::vector<bool> defined;
std::vector<Uninitialized> all_uninit;

bool decl_error = false;
bool type_error = false;
std::string decl_error_msg;
std::string type_error_msg;

void syntax_error();
Token expect(TokenType);
void parse_program();
void parse_scope();
void parse_scope_list();
void parse_id_list(std::vector<Token>& ids);
void parse_var_decl();
VarType parse_type_name();
void parse_stmt_list();
void parse_stmt();
void parse_assign_stmt();
void parse_while_stmt();
VarType parse_expr();
VarType parse_arithmetic_expr();
VarType parse_boolean_expr();
Token parse_arithmetic_operator();
Token parse_binary_boolean_operator();
Token parse_relational_operator();
VarType parse_primary();
VarType parse_arithmetic_primary();
VarType parse_boolean_primary();
VarType parse_bool_const();
VarType parse_condition();
void record_decl_error(std::string type, std::string name);
void record_type_error(int line, std::string constraint);
void declare(Token t, VarType type);
int lookup(std::string name);
VarType reference(Token t, bool is_used);
VarType check_binary(Token op, VarType t1, VarType t2);
VarType check_not(Token op, VarType t1);
void check_assign(int line, VarType ltype, VarType rtype);
bool is_numeric(VarType t);

void syntax_error() {
    printf("Syntax Error &!#@\n");
    exit(1);
}

Token expect(TokenType expected) {
    Token t = lexer.GetToken();
    if (t.token_type != expected) {
        syntax_error();
    }
    return t;
}

void parse_program() {
    if (peek1 != LBRACE) syntax_error();
    parse_scope();
    if (peek1 != END_OF_FILE) syntax_error();
}

void parse_scope() {
    expect(LBRACE);
    scopes_stack.push_back({});
    parse_scope_list();
    scopes_stack.pop_back();
    expect(RBRACE);
}

void parse_scope_list() {
    if (peek1 == LBRACE) parse_scope();
    else if (peek1 == WHILE) parse_stmt();
    else if (peek1 == ID) {
        if (peek2 == COLON || peek2 == COMMA) parse_var_decl();
        else if (peek2 == EQUAL) parse_stmt();
        else syntax_error();
    }
    else syntax_error();

    if (peek1 == LBRACE || peek1 == ID || peek1 == WHILE) parse_scope_list();
    else if (peek1 == RBRACE) return;
    else syntax_error();
}

void parse_id_list(std::vector<Token>& ids){
    ids.push_back(expect(ID));
    if (peek1 == COMMA) {
        expect(COMMA);
        parse_id_list(ids);
    }
    else if (peek1 == COLON) return;
    else syntax_error();
}

void parse_var_decl(){
    std::vector<Token> ids;
    parse_id_list(ids);
    expect(COLON);
    VarType type = parse_type_name();
    expect(SEMICOLON);
    for (Token& t : ids) {
        declare(t, type);
    }
}

VarType parse_type_name(){
    switch (peek1) {
    case REAL:
        expect(REAL);
        return T_REAL;
    case INT:
        expect(INT);
        return T_INT;
    case BOOLEAN:
        expect(BOOLEAN);
        return T_BOOL;
    case STRING:
        expect(STRING);
        return T_STR;
    default:
        syntax_error();
        return T_ERR;
    }
}

void parse_stmt_list(){
    parse_stmt();
    if (peek1 == ID || peek1 == WHILE) parse_stmt_list();
    else if (peek1 == RBRACE) return;
    else syntax_error();
}

void parse_stmt(){
    if (peek1 == ID) parse_assign_stmt();
    else if (peek1 == WHILE) parse_while_stmt();
    else syntax_error();
}

void parse_assign_stmt(){
    Token lhs = expect(ID);
    VarType ltype = reference(lhs, false);
    expect(EQUAL);
    VarType rtype = parse_expr();
    expect(SEMICOLON);
    check_assign(lhs.line_no, ltype, rtype);


    int i = lookup(lhs.lexeme);
    if (i != -1) defined[i] = true;
}

void parse_while_stmt(){
    Token t = expect(WHILE);
    expect(LPAREN);
    VarType con_t = parse_condition();
    if (con_t != T_ERR && con_t != T_BOOL) record_type_error(t.line_no, "C10");
    expect(RPAREN);

    std::vector<bool> copy_def = defined;
    if (peek1 == LBRACE) {
        expect(LBRACE);
        parse_stmt_list();
        expect(RBRACE);
    }
    else if (peek1 == ID || peek1 == WHILE) parse_stmt();
    else syntax_error();

    defined = copy_def;
}

VarType parse_expr(){
    if (peek1 == PLUS || peek1 == MINUS || peek1 == MULT || peek1 == DIV) return parse_arithmetic_expr();
    else if (peek1 == AND || peek1 == OR || peek1 == XOR || peek1 == GREATER || peek1 == GTEQ || peek1 == LESS || peek1 == NOTEQUAL || peek1 == LTEQ || peek1 == NOT) return parse_boolean_expr();
    else if (peek1 == ID || peek1 == NUM || peek1 == REALNUM || peek1 == STRING_CONSTANT || peek1 == TRUE || peek1 == FALSE) return parse_primary();
    else syntax_error();
    return T_ERR;
}

VarType parse_arithmetic_expr(){
    if (peek1 == PLUS || peek1 == MINUS || peek1 == MULT || peek1 == DIV) {
        Token op = parse_arithmetic_operator();
        VarType t1 = parse_arithmetic_expr();
        VarType t2 = parse_arithmetic_expr();
        return check_binary(op, t1, t2);
    }
    else if (peek1 == ID || peek1 == NUM || peek1 == REALNUM || peek1 == STRING_CONSTANT) return parse_arithmetic_primary();
    else syntax_error();
    return T_ERR;
}

VarType parse_boolean_expr(){
    if (peek1 == NOT) {
        Token op = expect(NOT);
        VarType t = parse_boolean_expr();
        return check_not(op, t);
    }
    else if (peek1 == GREATER || peek1 == GTEQ || peek1 == LESS || peek1 == NOTEQUAL || peek1 == LTEQ) {
        Token op = parse_relational_operator();
        VarType t1 = parse_expr();
        VarType t2 = parse_expr();
        return check_binary(op, t1, t2);
    }
    else if (peek1 == AND || peek1 == OR || peek1 == XOR) {
        Token op = parse_binary_boolean_operator();
        VarType t1 = parse_boolean_expr();
        VarType t2 = parse_boolean_expr();
        return check_binary(op, t1, t2);
    }
    else if (peek1 == ID || peek1 == TRUE || peek1 == FALSE) return parse_boolean_primary();
    else syntax_error();
    return T_ERR;
}

Token parse_arithmetic_operator(){
    switch (peek1) {
    case PLUS:
        return expect(PLUS);
    case MINUS:
        return expect(MINUS);
    case MULT:
        return expect(MULT);
    case DIV:
        return expect(DIV);
    default:
        syntax_error();
        return Token();
    }
}

Token parse_binary_boolean_operator(){
    switch (peek1) {
    case AND:
        return expect(AND);
    case OR:
        return expect(OR);
    case XOR:
        return expect(XOR);
    default:
        syntax_error();
        return Token();
    }
}

VarType parse_condition(){
    return parse_boolean_expr();
}

Token parse_relational_operator(){
    switch (peek1) {
    case GREATER:
        return expect(GREATER);
    case GTEQ:
        return expect(GTEQ);
    case LESS:
        return expect(LESS);
    case NOTEQUAL:
        return expect(NOTEQUAL);
    case LTEQ:
        return expect(LTEQ);
    default:
        syntax_error();
        return Token();
    }
}

VarType parse_primary(){
    switch (peek1) {
    case TRUE:
        return parse_bool_const();
    case FALSE:
        return parse_bool_const();
    case ID:
        return reference(expect(ID), true);
    case NUM:
        expect(NUM);
        return T_INT;
    case REALNUM:
        expect(REALNUM);
        return T_REAL;
    case STRING_CONSTANT:
        expect(STRING_CONSTANT);
        return T_STR;
    default:
        syntax_error();
        return T_ERR;
    }
}

VarType parse_arithmetic_primary(){
    switch (peek1) {
    case ID:
        return reference(expect(ID), true);
    case NUM:
        expect(NUM);
        return T_INT;
    case REALNUM:
        expect(REALNUM);
        return T_REAL;
    case STRING_CONSTANT:
        expect(STRING_CONSTANT);
        return T_STR;
    default:
        syntax_error();
        return T_ERR;
    }
}

VarType parse_boolean_primary(){
    switch (peek1) {
    case TRUE:
        return parse_bool_const();
    case FALSE:
        return parse_bool_const();
    case ID:
        return reference(expect(ID), true);
    default:
        syntax_error();
        return T_ERR;
    }
}

VarType parse_bool_const(){
    if (peek1 == TRUE) {
        expect(TRUE);
        return T_BOOL;
    }
    else if (peek1 == FALSE) {
        expect(FALSE);
        return T_BOOL;
    }
    else syntax_error();
    return T_ERR;
}

void record_decl_error(std::string type, std::string name) {
    if (decl_error) return;
    decl_error = true;
    decl_error_msg = "ERROR CODE " + type + " " + name;
}

void record_type_error(int line, std::string constraint) {
    if (type_error) return;
    type_error = true;
    type_error_msg = "TYPE MISMATCH " + std::to_string(line) + " " + constraint;
}

void declare(Token t, VarType type) {
    for (int i : scopes_stack.back()) {
        if (all_declarations[i].name == t.lexeme) {
            record_decl_error("1.1", t.lexeme);
            return;
        }
    }

    all_declarations.push_back({ t.lexeme, type, t.line_no, false });
    defined.push_back(false);
    scopes_stack.back().push_back(all_declarations.size() - 1);
}

int lookup(std::string name) {
    for (int s = scopes_stack.size() - 1; s >= 0; s--) {
        for (int i : scopes_stack[s]) {
            if (all_declarations[i].name == name) {
                return i;
            }
        }
    }
    return -1;
}

VarType reference(Token t, bool is_used) {
    int i = lookup(t.lexeme);
    if (i == -1) {
        record_decl_error("1.2", t.lexeme);
        return T_ERR;
    }
    all_declarations[i].used = true;
    all_references.push_back({ t.lexeme, t.line_no, all_declarations[i].line });

    if (is_used && !defined[i]) all_uninit.push_back({ t.lexeme, t.line_no });

    return all_declarations[i].type;
}

VarType check_binary(Token op, VarType t1, VarType t2) {
    if (t1 == T_ERR || t2 == T_ERR) return T_ERR;
    int line = op.line_no;

    switch (op.token_type) {
    case PLUS:
    case MINUS:
    case MULT:
    case DIV:
        if (t1 == T_BOOL || t2 == T_BOOL) {
            record_type_error(line, "C4");
            return T_ERR;
        }
        if (t1 == T_STR && t2 != T_STR) {
            record_type_error(line, "C7");
            return T_ERR;
        }
        if (t2 == T_STR && op.token_type == MULT && (t1 != T_STR && t1 != T_INT)) {
            record_type_error(line, "C8");
            return T_ERR;
        }
        if (t2 == T_STR && op.token_type != MULT && t1 != T_STR) {
            record_type_error(line, "C8'");
            return T_ERR;
        }

        if (t1 == T_STR || t2 == T_STR) return T_STR;
        if (t1 == T_REAL || t2 == T_REAL) return T_REAL;
        if (op.token_type == DIV) return T_REAL;
        return T_INT;
        break;
    case AND:
    case OR:
    case XOR:
        if (t1 != T_BOOL || t2 != T_BOOL) {
            record_type_error(line, "C5");
            return T_ERR;
        }

        return T_BOOL;
        break;
    case GREATER:
    case GTEQ:
    case LESS:
    case NOTEQUAL:
    case LTEQ:
        if ((is_numeric(t1) && !is_numeric(t2)) || (is_numeric(t2) && !is_numeric(t1))) {
            record_type_error(line, "C9");
            return T_ERR;
        }
        else if (!is_numeric(t1) && (t1 != t2)) {
            record_type_error(line, "C6");
            return T_ERR;
        }
        
        return T_BOOL;
        break;
    default:
        break;  
    }

    return T_ERR;
}

VarType check_not(Token op, VarType t) {
    if (t == T_ERR) return T_ERR;
    if (t != T_BOOL) {
        record_type_error(op.line_no, "C11");
        return T_ERR;

    }

    return T_BOOL;
}

bool is_numeric(VarType t) {
    return (t == T_INT || t == T_REAL);
}

void check_assign(int line, VarType ltype, VarType rtype) {
    if (ltype == T_ERR || rtype == T_ERR) return;

    if ((ltype == T_BOOL || ltype == T_STR) && rtype != ltype) record_type_error(line, "C1");
    else if (ltype == T_INT && rtype != T_INT && rtype != T_BOOL) record_type_error(line, "C2");
    else if (ltype == T_REAL && rtype != T_INT && rtype != T_REAL) record_type_error(line, "C3");
}


int main()
{
    parse_program();

    if (decl_error) { printf("%s\n", decl_error_msg.c_str()); return 0; }

    for (Declaration& d : all_declarations)
        if (!d.used) { printf("ERROR CODE 1.3 %s\n", d.name.c_str()); return 0; }

    if (type_error) { printf("%s\n", type_error_msg.c_str()); return 0; }

    if (!all_uninit.empty()) {
        for (Uninitialized& i : all_uninit) {
            printf("UNINITIALIZED %s %d\n", i.name.c_str(), i.line);
        }
        return 0;
    }

    for (Reference& r : all_references)
        printf("%s %d %d\n", r.name.c_str(), r.ref_line, r.decl_line);
}