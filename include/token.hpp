#pragma once

#include <string>

namespace mini {

enum class TokenKind {
    EndOfFile,
    IntKw,
    BoolKw,
    IfKw,
    ElseKw,
    WhileKw,
    PrintKw,
    TrueKw,
    FalseKw,
    Identifier,
    IntLiteral,
    Assign,       // =
    Plus,
    Minus,
    Star,
    Slash,
    Eq,
    Neq,
    Lt,
    Le,
    Gt,
    Ge,
    AndAnd,
    OrOr,
    Bang,
    LParen,
    RParen,
    LBrace,
    RBrace,
    Comma,
    Semicolon,
    Invalid
};

struct Token {
    TokenKind kind = TokenKind::EndOfFile;
    std::string lexeme;
    int line = 0;
    int column = 0;
    int intValue = 0;

    std::string kindName() const;
};

}  // namespace mini
