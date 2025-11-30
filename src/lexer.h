#ifndef LEXER_H
#define LEXER_H

#include <vector>
#include <string>
#include <map>

enum TokenType {
    // Special tokens
    TOK_EOF,
    TOK_IDENTIFIER,
    TOK_NUMBER,
    
    // Keywords
    TOK_FN,
    TOK_LET,
    TOK_RETURN,
    TOK_IF,
    TOK_ELSE,
    
    // Operators
    TOK_PLUS,        // +
    TOK_MINUS,       // -
    TOK_STAR,        // *
    TOK_SLASH,       // /
    TOK_LESS,        // <
    TOK_GREAT,     // >
    TOK_EQUAL_EQUAL, // ==
    TOK_EQUAL,       // =
    
    // Delimiters
    TOK_LPAREN,      // (
    TOK_RPAREN,      // )
    TOK_LBRACE,      // {
    TOK_RBRACE,      // }
    TOK_COMMA,       // ,
    TOK_SEMICOLON,   // ;
    
    // Error token
    TOK_ERROR
};

struct Token {
    TokenType type;
    std::string data;

    Token(TokenType type, std::string data) : type(type), data(data) {}
};

class Lexer {
public:
    std::vector<Token> tokens;
    Lexer(std::string input);
private:
    int position;
    std::string input;

    void lexNum();
    void lexWord();
    void lexSymbol();
    void eatComment();

    inline static std::map<std::string, TokenType> keywords = {
        {"fn", TOK_FN},
        {"let", TOK_LET},
        {"return", TOK_RETURN},
        {"if", TOK_IF},
        {"else", TOK_ELSE},
    };

    inline static std::map<char, TokenType> symbols = {
        {'+', TOK_PLUS},
        {'-', TOK_MINUS},
        {'*', TOK_STAR},
        {'/', TOK_SLASH},
        {'<', TOK_LESS},
        {'>', TOK_GREAT},
        {'(', TOK_LPAREN},
        {')', TOK_RPAREN},
        {'{', TOK_LBRACE},
        {'}', TOK_RBRACE},
        {',', TOK_COMMA},
        {';', TOK_SEMICOLON}
    };
};

Lexer::Lexer(std::string input) : position(0), input(input) {
    while(position < input.size()) {
        char c = input[position];

        if(c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            position++;
        }
        else if(c >= '0' && c <= '9') {
            lexNum();
        }
        else if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            lexWord();
        }
        else if(c == '/' && position + 1 < input.size() && input[position + 1] == '/') {
            eatComment();
        }
        else {
            lexSymbol();
        }
    }

    tokens.push_back(Token(TOK_EOF, ""));
}

void Lexer::lexNum() {
    std::string data = "";

    while(position < input.size()) {
        char c = input[position];

        if(!(c >= '0' && c <= '9')) break;

        data += c;
        position++;
    }

    tokens.push_back(Token(TOK_NUMBER, data));
}

void Lexer::lexWord() {
    std::string data = "";

    while(position < input.size()) {
        char c = input[position];

        if(!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) break;

        data += c;
        position++;
    }

    tokens.push_back(Token(keywords.contains(data) ? keywords[data] : TOK_IDENTIFIER, data));
}

void Lexer::lexSymbol() {
    char c = input[position];

    if(symbols.contains(c)) {
        tokens.push_back(Token(symbols[c], std::string(1, c)));
    }
    else if(c == '=') {
        if(position + 1 < input.size() && input[position + 1] == '=') {
            tokens.push_back(Token(TOK_EQUAL_EQUAL, "=="));
            position++;
        }
        else {
            tokens.push_back(Token(TOK_EQUAL, "="));
        }
    }
    else {
        tokens.push_back(Token(TOK_ERROR, std::string(1, c)));
    }

    position++;
}

void Lexer::eatComment() {
    while(position < input.size() && input[position] != '\n') {
        position++;
    }
}

#endif