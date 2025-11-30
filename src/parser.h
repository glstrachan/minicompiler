#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"
#include <iostream>

class Parser {
public:
    Parser(const std::vector<Token>& tokens);
    std::unique_ptr<ProgramNode> program;

private:
    int current;
    const std::vector<Token>& tokens;

    std::unique_ptr<ProgramNode> parseProgram();
    std::unique_ptr<FunctionNode> parseFunction();
    std::unique_ptr<BlockNode> parseBlock();
    std::unique_ptr<StatementNode> parseStatement();
    std::unique_ptr<LetStatementNode> parseLetStatement();
    std::unique_ptr<ReturnStatementNode> parseReturnStatement();
    std::unique_ptr<IfStatementNode> parseIfStatement();
    std::unique_ptr<ExpressionStatementNode> parseExpressionStatement();
    
    std::unique_ptr<ExpressionNode> parseExpression(int min_precedence);
    std::unique_ptr<ExpressionNode> parseUnaryExpression();
    std::unique_ptr<ExpressionNode> parsePrimaryExpression();
    std::unique_ptr<NumberLiteralNode> parseNumberLiteral();
    std::unique_ptr<VariableNode> parseVariable();
    std::unique_ptr<CallExpressionNode> parseCallExpression();

    inline static std::map<BinaryOperator, int> precedence_map = {
        {BinaryOperator::EqualEqual, 1},
        {BinaryOperator::Less,       1},
        {BinaryOperator::Great,    1},
        {BinaryOperator::Plus,       2},
        {BinaryOperator::Minus,      2},
        {BinaryOperator::Star,       3},
        {BinaryOperator::Slash,      3}
    };

    inline static std::map<TokenType, BinaryOperator> token_to_operator = {
        {TOK_PLUS,        BinaryOperator::Plus},
        {TOK_MINUS,       BinaryOperator::Minus},
        {TOK_STAR,        BinaryOperator::Star},
        {TOK_SLASH,       BinaryOperator::Slash},
        {TOK_LESS,        BinaryOperator::Less},
        {TOK_GREAT,       BinaryOperator::Great},
        {TOK_EQUAL_EQUAL, BinaryOperator::EqualEqual}
    };
};

Parser::Parser(const std::vector<Token>& tokens) : current(0), tokens(tokens) {
    program = parseProgram();
}

std::unique_ptr<ProgramNode> Parser::parseProgram() {
    auto program = std::make_unique<ProgramNode>();

    while(tokens[current].type != TOK_EOF) {
        program->functions.push_back(parseFunction());
    }

    return program;
}

std::unique_ptr<FunctionNode> Parser::parseFunction() {
    auto function = std::make_unique<FunctionNode>();

    current++; // TOK_FN

    function->name = tokens[current].data;
    current++; // TOK_IDENTIFIER

    current++; // TOK_LPAREN

    while(tokens[current].type == TOK_IDENTIFIER) {
        function->parameters.push_back(tokens[current].data);
        current++; // TOK_IDENTIFIER

        if(tokens[current].type == TOK_COMMA) current++;
    }

    current++; // TOK_RPAREN

    function->body = parseBlock();

    return function;
}

std::unique_ptr<BlockNode> Parser::parseBlock() {
    auto block = std::make_unique<BlockNode>();

    current++; // TOK_LBRACE

    while(tokens[current].type != TOK_RBRACE) {
        block->statements.push_back(parseStatement());
    }

    current++; // TOK_RBRACE

    return block;
}

std::unique_ptr<StatementNode> Parser::parseStatement() {
    TokenType type = tokens[current].type;

    if(type == TOK_LET) {
        return parseLetStatement();
    }
    else if(type == TOK_RETURN) {
        return parseReturnStatement();
    }
    else if(type == TOK_IF) {
        return parseIfStatement();
    }
    else {
        return parseExpressionStatement();
    }
}

std::unique_ptr<LetStatementNode> Parser::parseLetStatement() {
    auto statement = std::make_unique<LetStatementNode>();

    current++; // TOK_LET

    statement->variable = tokens[current].data;
    current++; // TOK_IDENTIFIER

    current++; // TOK_EQUAL

    statement->initializer = parseExpression(0);

    current++; // TOK_SEMICOLON

    return statement;
}

std::unique_ptr<ReturnStatementNode> Parser::parseReturnStatement() {
    auto statement = std::make_unique<ReturnStatementNode>();

    current++; // TOK_RETURN

    statement->expression = parseExpression(0);

    current++; // TOK_SEMICOLON

    return statement;
}

std::unique_ptr<IfStatementNode> Parser::parseIfStatement() {
    auto statement = std::make_unique<IfStatementNode>();
    current++; // TOK_IF

    statement->condition = parseExpression(0);
    statement->then_block = parseBlock();

    if(tokens[current].type == TOK_ELSE) {
        current++; // TOK_ELSE
        statement->else_block = parseBlock();
    }

    return statement;
}

std::unique_ptr<ExpressionStatementNode> Parser::parseExpressionStatement() {
    auto statement = std::make_unique<ExpressionStatementNode>();
    statement->expression = parseExpression(0);

    current++; // TOK_SEMICOLON

    return statement;
}

std::unique_ptr<ExpressionNode> Parser::parseExpression(int min_precedence) {
    auto left = parseUnaryExpression();

    if(!token_to_operator.contains(tokens[current].type)) return left;
    int precedence = precedence_map[token_to_operator[tokens[current].type]];

    while(precedence >= min_precedence) {
        BinaryOperator op = token_to_operator[tokens[current].type];
        current++; // Binary Operator Token
        
        auto right = parseExpression(precedence + 1);

        auto binary = std::make_unique<BinaryExpressionNode>();
        binary->left = std::move(left);
        binary->right = std::move(right);
        binary->op = op;

        left = std::move(binary);

        if(!token_to_operator.contains(tokens[current].type)) break;
        precedence = precedence_map[token_to_operator[tokens[current].type]];
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseUnaryExpression() {
    if(tokens[current].type == TOK_MINUS) {
        auto unary = std::make_unique<UnaryExpressionNode>();
        unary->op = UnaryOperator::Minus;

        current++; // TOK_MINUS

        unary->expression = parseUnaryExpression();
        return unary;
    }
    else {
        return parsePrimaryExpression();
    }
}

std::unique_ptr<ExpressionNode> Parser::parsePrimaryExpression() {
    TokenType type = tokens[current].type;

    if(type == TOK_NUMBER) {
        return parseNumberLiteral();
    }
    else if(type == TOK_IDENTIFIER) {
        if(tokens[current + 1].type == TOK_LPAREN) {
            return parseCallExpression();
        }
        else {
            return parseVariable();
        }
    }
    else {
        current++; // TOK_LPAREN
        auto expression = parseExpression(0);
        current++; // TOK_RPAREN

        return expression;
    }
}

std::unique_ptr<NumberLiteralNode> Parser::parseNumberLiteral() {
    auto expression = std::make_unique<NumberLiteralNode>();

    expression->value = std::stoi(tokens[current].data);
    current++;

    return expression;
}

std::unique_ptr<VariableNode> Parser::parseVariable() {
    auto expression = std::make_unique<VariableNode>();

    expression->variable = tokens[current].data;
    current++;

    return expression;
}

std::unique_ptr<CallExpressionNode> Parser::parseCallExpression() {
    auto expression = std::make_unique<CallExpressionNode>();

    expression->function = tokens[current].data;
    current++; // TOK_IDENTIFIER
    current++; // TOK_LPAREN

    while(tokens[current].type != TOK_RPAREN) {
        expression->arguments.push_back(parseExpression(0));

        if(tokens[current].type == TOK_COMMA) current++;
    }

    current++; // TOK_RPAREN

    return expression;
}

#endif