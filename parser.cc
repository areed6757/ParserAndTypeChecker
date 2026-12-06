#include "lexer.h"
#include <stdio.h>
#include <cstdlib>

LexicalAnalyzer lexer;

#define peek1 lexer.peek(1).token_type
#define peek2 lexer.peek(2).token_type

void syntax_error();
Token expect(TokenType);
void parse_program();
void parse_scope();
void parse_scope_list();
void parse_id_list();
void parse_var_decl();
void parse_type_name();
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
    parse_scope_list();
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

void parse_id_list(){
    expect(ID);
    if (peek1 == COMMA) {
        expect(COMMA);
        parse_id_list();
    }
    else if (peek1 == COLON) return;
    else syntax_error();
}

void parse_var_decl(){
    parse_id_list();
    expect(COLON);
    parse_type_name();
    expect(SEMICOLON);
}

void parse_type_name(){
    switch (peek1) {
    case REAL:
        expect(REAL);
        break;
    case INT:
        expect(INT);
        break;
    case BOOLEAN:
        expect(BOOLEAN);
        break;
    case STRING:
        expect(STRING);
        break;
    default:
        syntax_error();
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
    expect(ID);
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
        expect(ID);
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
        expect(ID);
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
        expect(ID);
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

int main()
{
    parse_program();
}