#include "lexer.hpp"

#include <cctype>
#include <unordered_map>

namespace mini {

namespace {

const std::unordered_map<std::string, TokenKind> kKeywords = {
    {"int", TokenKind::IntKw},     {"bool", TokenKind::BoolKw},
    {"if", TokenKind::IfKw},       {"else", TokenKind::ElseKw},
    {"while", TokenKind::WhileKw}, {"print", TokenKind::PrintKw},
    {"true", TokenKind::TrueKw},   {"false", TokenKind::FalseKw},
};

}  // namespace

Lexer::Lexer(std::string source, ErrorReporter& reporter)
    : source_(std::move(source)), reporter_(reporter) {}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    for (;;) {
        Token t = nextToken();
        tokens.push_back(t);
        if (t.kind == TokenKind::EndOfFile || t.kind == TokenKind::Invalid) break;
    }
    return tokens;
}

char Lexer::peek() const {
    if (pos_ >= source_.size()) return '\0';
    return source_[pos_];
}

char Lexer::advance() {
    char c = peek();
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    if (pos_ < source_.size()) pos_++;
    return c;
}

bool Lexer::match(char c) {
    if (peek() != c) return false;
    advance();
    return true;
}

void Lexer::skipWhitespaceAndComments() {
    for (;;) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }
        if (c == '/' && pos_ + 1 < source_.size() && source_[pos_ + 1] == '/') {
            while (peek() != '\0' && peek() != '\n') advance();
            continue;
        }
        break;
    }
}

Token Lexer::makeToken(TokenKind kind, const std::string& lexeme, int intVal) {
    Token t;
    t.kind = kind;
    t.lexeme = lexeme;
    t.line = line_;
    t.column = column_ - static_cast<int>(lexeme.size());
    t.intValue = intVal;
    return t;
}

Token Lexer::identifierOrKeyword() {
    int startLine = line_;
    int startCol = column_;
    std::string text;
    while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
        text += advance();
    }
    auto it = kKeywords.find(text);
    TokenKind kind =
        (it != kKeywords.end()) ? it->second : TokenKind::Identifier;
    Token t = makeToken(kind, text);
    t.line = startLine;
    t.column = startCol;
    return t;
}

Token Lexer::number() {
    int startLine = line_;
    int startCol = column_;
    std::string text;
    int value = 0;
    while (std::isdigit(static_cast<unsigned char>(peek()))) {
        char c = advance();
        value = value * 10 + (c - '0');
        text += c;
    }
    Token t = makeToken(TokenKind::IntLiteral, text, value);
    t.line = startLine;
    t.column = startCol;
    return t;
}

Token Lexer::invalid(char c) {
    std::string lex(1, c);
    reporter_.error("unexpected character '" + lex + "'", line_, column_);
    return makeToken(TokenKind::Invalid, lex);
}

Token Lexer::nextToken() {
    skipWhitespaceAndComments();
    if (peek() == '\0') return makeToken(TokenKind::EndOfFile, "");

    char c = advance();

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        pos_--;
        column_--;
        return identifierOrKeyword();
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
        pos_--;
        column_--;
        return number();
    }

    switch (c) {
        case '(': return makeToken(TokenKind::LParen, "(");
        case ')': return makeToken(TokenKind::RParen, ")");
        case '{': return makeToken(TokenKind::LBrace, "{");
        case '}': return makeToken(TokenKind::RBrace, "}");
        case ',': return makeToken(TokenKind::Comma, ",");
        case ';': return makeToken(TokenKind::Semicolon, ";");
        case '+': return makeToken(TokenKind::Plus, "+");
        case '-': return makeToken(TokenKind::Minus, "-");
        case '*': return makeToken(TokenKind::Star, "*");
        case '/': return makeToken(TokenKind::Slash, "/");
        case '!':
            if (match('=')) return makeToken(TokenKind::Neq, "!=");
            return makeToken(TokenKind::Bang, "!");
        case '=':
            if (match('=')) return makeToken(TokenKind::Eq, "==");
            return makeToken(TokenKind::Assign, "=");
        case '<':
            if (match('=')) return makeToken(TokenKind::Le, "<=");
            return makeToken(TokenKind::Lt, "<");
        case '>':
            if (match('=')) return makeToken(TokenKind::Ge, ">=");
            return makeToken(TokenKind::Gt, ">");
        case '&':
            if (match('&')) return makeToken(TokenKind::AndAnd, "&&");
            return invalid(c);
        case '|':
            if (match('|')) return makeToken(TokenKind::OrOr, "||");
            return invalid(c);
        default:
            return invalid(c);
    }
}

}  // namespace mini
