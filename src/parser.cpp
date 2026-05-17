#include "parser.hpp"

namespace mini {

Parser::Parser(std::vector<Token> tokens, ErrorReporter& reporter)
    : tokens_(std::move(tokens)), reporter_(reporter) {}

const Token& Parser::peek() const {
    if (pos_ >= tokens_.size()) return tokens_.back();
    return tokens_[pos_];
}

const Token& Parser::previous() const {
    if (pos_ == 0) return tokens_[0];
    return tokens_[pos_ - 1];
}

bool Parser::isAtEnd() const { return peek().kind == TokenKind::EndOfFile; }

bool Parser::check(TokenKind kind) const {
    if (isAtEnd()) return false;
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (!check(kind)) return false;
    advance();
    return true;
}

bool Parser::match(const std::initializer_list<TokenKind>& kinds) {
    for (TokenKind k : kinds) {
        if (check(k)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::advance() {
    if (!isAtEnd()) pos_++;
    return previous();
}

Token Parser::consume(TokenKind kind, const std::string& message) {
    if (check(kind)) return advance();
    reporter_.error(message, peek().line, peek().column);
    return peek();
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().kind == TokenKind::Semicolon) return;
        switch (peek().kind) {
            case TokenKind::IntKw:
            case TokenKind::BoolKw:
            case TokenKind::IfKw:
            case TokenKind::WhileKw:
            case TokenKind::PrintKw:
            case TokenKind::LBrace:
            case TokenKind::RBrace:
                return;
            default:
                break;
        }
        advance();
    }
}

std::unique_ptr<Program> Parser::parse() { return parseProgram(); }

std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>();
    parseDeclList(*program);
    parseStmtList(program->statements);
    if (!isAtEnd()) {
        reporter_.error("unexpected tokens after program end", peek().line, peek().column);
    }
    return program;
}

void Parser::parseDeclList(Program& program) {
    while (check(TokenKind::IntKw) || check(TokenKind::BoolKw)) {
        auto decl = parseDecl();
        if (decl) program.declarations.push_back(*decl);
    }
}

std::unique_ptr<Decl> Parser::parseDecl() {
    int line = peek().line;
    Type ty = parseType();
    Decl decl;
    decl.type = ty;
    decl.line = line;
    parseIdList(decl.names);
    consume(TokenKind::Semicolon, "expected ';' after declaration");
    return std::make_unique<Decl>(decl);
}

Type Parser::parseType() {
    if (match(TokenKind::IntKw)) return Type::Int();
    if (match(TokenKind::BoolKw)) return Type::Bool();
    reporter_.error("expected type 'int' or 'bool'", peek().line, peek().column);
    return Type::Error();
}

void Parser::parseIdList(std::vector<std::string>& names) {
    Token id = consume(TokenKind::Identifier, "expected identifier");
    names.push_back(id.lexeme);
    while (match(TokenKind::Comma)) {
        Token next = consume(TokenKind::Identifier, "expected identifier after ','");
        names.push_back(next.lexeme);
    }
}

void Parser::parseStmtList(std::vector<std::unique_ptr<Stmt>>& out) {
    while (check(TokenKind::IfKw) || check(TokenKind::WhileKw) ||
           check(TokenKind::PrintKw) || check(TokenKind::Identifier) ||
           check(TokenKind::LBrace)) {
        auto stmt = parseStmt();
        if (stmt) out.push_back(std::move(stmt));
        else synchronize();
    }
}

std::unique_ptr<Stmt> Parser::parseStmt() {
    if (check(TokenKind::IfKw)) return parseIfStmt();
    if (check(TokenKind::WhileKw)) return parseWhileStmt();
    if (check(TokenKind::PrintKw)) return parsePrintStmt();
    if (check(TokenKind::LBrace)) return parseBlock();
    if (check(TokenKind::Identifier)) return parseAssignOrExprStmt();
    reporter_.error("expected statement", peek().line, peek().column);
    return nullptr;
}

std::unique_ptr<Stmt> Parser::parseAssignOrExprStmt() {
    Token id = advance();
    if (!match(TokenKind::Assign)) {
        reporter_.error("expected '=' in assignment", peek().line, peek().column);
        return nullptr;
    }
    int line = id.line;
    auto value = parseExpr();
    consume(TokenKind::Semicolon, "expected ';' after assignment");
    return Stmt::makeAssign(id.lexeme, std::move(value), line);
}

std::unique_ptr<Stmt> Parser::parseIfStmt() {
    int line = peek().line;
    advance();  // if
    consume(TokenKind::LParen, "expected '(' after 'if'");
    auto cond = parseExpr();
    consume(TokenKind::RParen, "expected ')' after if condition");
    auto thenBranch = parseStmt();
    std::unique_ptr<Stmt> elseBranch;
    if (match(TokenKind::ElseKw)) elseBranch = parseStmt();
    return Stmt::makeIf(std::move(cond), std::move(thenBranch), std::move(elseBranch), line);
}

std::unique_ptr<Stmt> Parser::parseWhileStmt() {
    int line = peek().line;
    advance();
    consume(TokenKind::LParen, "expected '(' after 'while'");
    auto cond = parseExpr();
    consume(TokenKind::RParen, "expected ')' after while condition");
    auto body = parseStmt();
    return Stmt::makeWhile(std::move(cond), std::move(body), line);
}

std::unique_ptr<Stmt> Parser::parseBlock() {
    int line = peek().line;
    advance();
    std::vector<std::unique_ptr<Stmt>> stmts;
    parseStmtList(stmts);
    consume(TokenKind::RBrace, "expected '}' to close block");
    return Stmt::makeBlock(std::move(stmts), line);
}

std::unique_ptr<Stmt> Parser::parsePrintStmt() {
    int line = peek().line;
    advance();
    consume(TokenKind::LParen, "expected '(' after 'print'");
    auto expr = parseExpr();
    consume(TokenKind::RParen, "expected ')' after print argument");
    consume(TokenKind::Semicolon, "expected ';' after print statement");
    return Stmt::makePrint(std::move(expr), line);
}

std::unique_ptr<Expr> Parser::parseExpr() { return parseLor(); }

std::unique_ptr<Expr> Parser::parseLor() {
    auto left = parseLand();
    return parseLorPrime(std::move(left));
}

std::unique_ptr<Expr> Parser::parseLorPrime(std::unique_ptr<Expr> left) {
    while (match(TokenKind::OrOr)) {
        int line = previous().line;
        auto right = parseLand();
        right = parseLandPrime(std::move(right));
        left = Expr::makeBin(BinOp::Or, std::move(left), std::move(right), line);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseLand() {
    auto left = parseRel();
    return parseLandPrime(std::move(left));
}

std::unique_ptr<Expr> Parser::parseLandPrime(std::unique_ptr<Expr> left) {
    while (match(TokenKind::AndAnd)) {
        int line = previous().line;
        auto right = parseRel();
        right = parseRelPrime(std::move(right));
        left = Expr::makeBin(BinOp::And, std::move(left), std::move(right), line);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseRel() {
    auto left = parseAdd();
    return parseRelPrime(std::move(left));
}

std::unique_ptr<Expr> Parser::parseRelPrime(std::unique_ptr<Expr> left) {
    while (match({TokenKind::Eq, TokenKind::Neq, TokenKind::Lt, TokenKind::Le,
                  TokenKind::Gt, TokenKind::Ge})) {
        BinOp op;
        switch (previous().kind) {
            case TokenKind::Eq: op = BinOp::Eq; break;
            case TokenKind::Neq: op = BinOp::Neq; break;
            case TokenKind::Lt: op = BinOp::Lt; break;
            case TokenKind::Le: op = BinOp::Le; break;
            case TokenKind::Gt: op = BinOp::Gt; break;
            case TokenKind::Ge: op = BinOp::Ge; break;
            default: op = BinOp::Eq; break;
        }
        int line = previous().line;
        auto right = parseAdd();
        right = parseAddPrime(std::move(right));
        left = Expr::makeBin(op, std::move(left), std::move(right), line);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseAdd() {
    auto left = parseMul();
    return parseAddPrime(std::move(left));
}

std::unique_ptr<Expr> Parser::parseAddPrime(std::unique_ptr<Expr> left) {
    while (match({TokenKind::Plus, TokenKind::Minus})) {
        BinOp op = (previous().kind == TokenKind::Plus) ? BinOp::Add : BinOp::Sub;
        int line = previous().line;
        auto right = parseMul();
        right = parseMulPrime(std::move(right));
        left = Expr::makeBin(op, std::move(left), std::move(right), line);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseMul() {
    auto left = parseUnary();
    return parseMulPrime(std::move(left));
}

std::unique_ptr<Expr> Parser::parseMulPrime(std::unique_ptr<Expr> left) {
    while (match({TokenKind::Star, TokenKind::Slash})) {
        BinOp op = (previous().kind == TokenKind::Star) ? BinOp::Mul : BinOp::Div;
        int line = previous().line;
        auto right = parseUnary();
        left = Expr::makeBin(op, std::move(left), std::move(right), line);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (match(TokenKind::Bang)) {
        int line = previous().line;
        auto operand = parseUnary();
        return Expr::makeUnary(UnaryOp::Not, std::move(operand), line);
    }
    if (match(TokenKind::Minus)) {
        int line = previous().line;
        auto operand = parseUnary();
        return Expr::makeUnary(UnaryOp::Neg, std::move(operand), line);
    }
    return parsePrimary();
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (match(TokenKind::TrueKw)) return Expr::makeBool(true, previous().line);
    if (match(TokenKind::FalseKw)) return Expr::makeBool(false, previous().line);
    if (match(TokenKind::IntLiteral)) {
        return Expr::makeInt(previous().intValue, previous().line);
    }
    if (match(TokenKind::Identifier)) {
        return Expr::makeId(previous().lexeme, previous().line);
    }
    if (match(TokenKind::LParen)) {
        auto e = parseExpr();
        consume(TokenKind::RParen, "expected ')' after expression");
        return e;
    }
    reporter_.error("expected expression", peek().line, peek().column);
    return Expr::makeInt(0, peek().line);
}

}  // namespace mini
