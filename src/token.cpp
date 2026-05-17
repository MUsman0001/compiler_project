#include "token.hpp"

namespace mini {

std::string Token::kindName() const {
    switch (kind) {
        case TokenKind::EndOfFile: return "EOF";
        case TokenKind::IntKw: return "INT";
        case TokenKind::BoolKw: return "BOOL";
        case TokenKind::IfKw: return "IF";
        case TokenKind::ElseKw: return "ELSE";
        case TokenKind::WhileKw: return "WHILE";
        case TokenKind::PrintKw: return "PRINT";
        case TokenKind::TrueKw: return "TRUE";
        case TokenKind::FalseKw: return "FALSE";
        case TokenKind::Identifier: return "ID";
        case TokenKind::IntLiteral: return "INT_LIT";
        case TokenKind::Assign: return "=";
        case TokenKind::Plus: return "+";
        case TokenKind::Minus: return "-";
        case TokenKind::Star: return "*";
        case TokenKind::Slash: return "/";
        case TokenKind::Eq: return "==";
        case TokenKind::Neq: return "!=";
        case TokenKind::Lt: return "<";
        case TokenKind::Le: return "<=";
        case TokenKind::Gt: return ">";
        case TokenKind::Ge: return ">=";
        case TokenKind::AndAnd: return "&&";
        case TokenKind::OrOr: return "||";
        case TokenKind::Bang: return "!";
        case TokenKind::LParen: return "(";
        case TokenKind::RParen: return ")";
        case TokenKind::LBrace: return "{";
        case TokenKind::RBrace: return "}";
        case TokenKind::Comma: return ",";
        case TokenKind::Semicolon: return ";";
        case TokenKind::Invalid: return "INVALID";
    }
    return "?";
}

}  // namespace mini
