#pragma once

#include "error.hpp"
#include "token.hpp"

#include <string>
#include <vector>

namespace mini {

class Lexer {
public:
    explicit Lexer(std::string source, ErrorReporter& reporter);

    std::vector<Token> tokenize();
    Token nextToken();

private:
    std::string source_;
    size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;
    ErrorReporter& reporter_;

    char peek() const;
    char advance();
    bool match(char c);
    void skipWhitespaceAndComments();
    Token makeToken(TokenKind kind, const std::string& lexeme, int intVal = 0);
    Token identifierOrKeyword();
    Token number();
    Token invalid(char c);
};

}  // namespace mini
