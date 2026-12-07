#include "lexer.h"
#include <stdio.h>
#include <cstdlib>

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

std::vector<Declaration> all_declarations;
std::vector<std::vector<int>> scopes_stack;
std::vector<Reference> all_references;

bool decl_error = false;
std::string decl_error_msg;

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
void parse_expr();
void parse_arithmetic_expr();
void parse_boolean_expr();
void parse_arithmetic_operator();
void parse_binary_boolean_operator();
void parse_relational_operator();
void parse_primary();
void parse_arithmetic_primary();
void parse_boolean_primary();
void parse_bool_const();
void parse_condition();
void record_decl_error(std::string type, std::string name);
void declare(Token t, VarType type);
int lookup(std::string name);
void reference(Token t);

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
    reference(expect(ID));
    expect(EQUAL);
    parse_expr();
    expect(SEMICOLON);
}

void parse_while_stmt(){
    expect(WHILE);
    expect(LPAREN);
    parse_condition();
    expect(RPAREN);
    if (peek1 == LBRACE) {
        expect(LBRACE);
        parse_stmt_list();
        expect(RBRACE);
    }
    else if (peek1 == ID || peek1 == WHILE) parse_stmt();
    else syntax_error();
}

void parse_expr(){
    if (peek1 == PLUS || peek1 == MINUS || peek1 == MULT || peek1 == DIV) parse_arithmetic_expr();
    else if (peek1 == AND || peek1 == OR || peek1 == XOR || peek1 == GREATER || peek1 == GTEQ || peek1 == LESS || peek1 == NOTEQUAL || peek1 == LTEQ || peek1 == NOT) parse_boolean_expr();
    else if (peek1 == ID || peek1 == NUM || peek1 == REALNUM || peek1 == STRING_CONSTANT || peek1 == TRUE || peek1 == FALSE) parse_primary();
    else syntax_error();
}

void parse_arithmetic_expr(){
    if (peek1 == PLUS || peek1 == MINUS || peek1 == MULT || peek1 == DIV) {
        parse_arithmetic_operator();
        parse_arithmetic_expr();
        parse_arithmetic_expr();
    }
    else if (peek1 == ID || peek1 == NUM || peek1 == REALNUM || peek1 == STRING_CONSTANT) parse_arithmetic_primary();
    else syntax_error();
}

void parse_boolean_expr(){
    if (peek1 == NOT) {
        expect(NOT);
        parse_boolean_expr();
    }
    else if (peek1 == GREATER || peek1 == GTEQ || peek1 == LESS || peek1 == NOTEQUAL || peek1 == LTEQ) {
        parse_relational_operator();
        parse_expr();
        parse_expr();
    }
    else if (peek1 == AND || peek1 == OR || peek1 == XOR) {
        parse_binary_boolean_operator();
        parse_boolean_expr();
        parse_boolean_expr();
    }
    else if (peek1 == ID || peek1 == TRUE || peek1 == FALSE) parse_boolean_primary();
    else syntax_error();
}

void parse_arithmetic_operator(){
    switch (peek1) {
    case PLUS:
        expect(PLUS);
        break;
    case MINUS:
        expect(MINUS);
        break;
    case MULT:
        expect(MULT);
        break;
    case DIV:
        expect(DIV);
        break;
    default:
        syntax_error();
    }
}

void parse_binary_boolean_operator(){
    switch (peek1) {
    case AND:
        expect(AND);
        break;
    case OR:
        expect(OR);
        break;
    case XOR:
        expect(XOR);
        break;
    default:
        syntax_error();
    }
}

void parse_condition(){
    parse_boolean_expr();
}

void parse_relational_operator(){
    switch (peek1) {
    case GREATER:
        expect(GREATER);
        break;
    case GTEQ:
        expect(GTEQ);
        break;
    case LESS:
        expect(LESS);
        break;
    case NOTEQUAL:
        expect(NOTEQUAL);
        break;
    case LTEQ:
        expect(LTEQ);
        break;
    default:
        syntax_error();
    }
}

void parse_primary(){
    switch (peek1) {
    case TRUE:
        parse_bool_const();
        break;
    case FALSE:
        parse_bool_const();
        break;
    case ID:
        reference(expect(ID));
        break;
    case NUM:
        expect(NUM);
        break;
    case REALNUM:
        expect(REALNUM);
        break;
    case STRING_CONSTANT:
        expect(STRING_CONSTANT);
        break;
    default:
        syntax_error();
    }
}

void parse_arithmetic_primary(){
    switch (peek1) {
    case ID:
        reference(expect(ID));
        break;
    case NUM:
        expect(NUM);
        break;
    case REALNUM:
        expect(REALNUM);
        break;
    case STRING_CONSTANT:
        expect(STRING_CONSTANT);
        break;
    default:
        syntax_error();
    }
}

void parse_boolean_primary(){
    switch (peek1) {
    case TRUE:
        parse_bool_const();
        break;
    case FALSE:
        parse_bool_const();
        break;
    case ID:
        reference(expect(ID));
        break;
    default:
        syntax_error();
    }
}

void parse_bool_const(){
    if (peek1 == TRUE) expect(TRUE);
    else if (peek1 == FALSE) expect(FALSE);
    else syntax_error();
}

void record_decl_error(std::string type, std::string name) {
    if (decl_error) return;
    decl_error = true;
    decl_error_msg = "ERROR CODE " + type + " " + name;
}

void declare(Token t, VarType type) {
    for (int i : scopes_stack.back()) {
        if (all_declarations[i].name == t.lexeme) {
            record_decl_error("1.1", t.lexeme);
            return;
        }
    }

    all_declarations.push_back({ t.lexeme, type, t.line_no, false });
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

void reference(Token t) {
    int i = lookup(t.lexeme);
    if (i == -1) {
        record_decl_error("1.2", t.lexeme);
        return;
    }
    all_declarations[i].used = true;
    all_references.push_back({ t.lexeme, t.line_no, all_declarations[i].line });
}

int main()
{
    parse_program();

    if (decl_error) { printf("%s\n", decl_error_msg.c_str()); return 0; }

    for (Declaration& d : all_declarations)
        if (!d.used) { printf("ERROR CODE 1.3 %s\n", d.name.c_str()); return 0; }

    // phases 3 and 4 will go here

    for (Reference& r : all_references)
        printf("%s %d %d\n", r.name.c_str(), r.ref_line, r.decl_line);
}