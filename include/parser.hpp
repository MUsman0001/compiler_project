#pragma once

#include "ast.hpp"
#include "error.hpp"
#include "token.hpp"

#include <memory>
#include <vector>

namespace mini {

// LL(1) predictive parser driven by FIRST/FOLLOW sets (see first_follow.hpp).
class Parser {
public:
    Parser(std::vector<Token> tokens, ErrorReporter& reporter);

    std::unique_ptr<Program> parse();

private:
    std::vector<Token> tokens_;
    size_t pos_ = 0;
    ErrorReporter& reporter_;

    const Token& peek() const;
    const Token& previous() const;
    bool isAtEnd() const;
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    bool match(const std::initializer_list<TokenKind>& kinds);
    Token advance();
    Token consume(TokenKind kind, const std::string& message);
    void synchronize();

    std::unique_ptr<Program> parseProgram();
    void parseDeclList(Program& program);
    std::unique_ptr<Decl> parseDecl();
    Type parseType();
    void parseIdList(std::vector<std::string>& names);
    void parseStmtList(std::vector<std::unique_ptr<Stmt>>& out);
    std::unique_ptr<Stmt> parseStmt();
    std::unique_ptr<Stmt> parseAssignOrExprStmt();
    std::unique_ptr<Stmt> parseIfStmt();
    std::unique_ptr<Stmt> parseWhileStmt();
    std::unique_ptr<Stmt> parseBlock();
    std::unique_ptr<Stmt> parsePrintStmt();

    std::unique_ptr<Expr> parseExpr();
    std::unique_ptr<Expr> parseLor();
    std::unique_ptr<Expr> parseLorPrime(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseLand();
    std::unique_ptr<Expr> parseLandPrime(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseRel();
    std::unique_ptr<Expr> parseRelPrime(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseAdd();
    std::unique_ptr<Expr> parseAddPrime(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseMul();
    std::unique_ptr<Expr> parseMulPrime(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePrimary();
};

}  // namespace mini
