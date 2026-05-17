#pragma once

#include "ast.hpp"
#include "error.hpp"
#include "symbol_table.hpp"

namespace mini {

class TypeChecker {
public:
    explicit TypeChecker(ErrorReporter& reporter);

    bool check(Program& program);
    const SymbolTable& symbolTable() const { return symbols_; }

private:
    ErrorReporter& reporter_;
    SymbolTable symbols_;

    void checkDecls(Program& program);
    void checkStmt(Stmt& stmt);
    Type checkExpr(Expr& expr);
    Type checkBin(BinOp op, Expr& left, Expr& right, int line);
    Type checkUnary(UnaryOp op, Expr& operand, int line);
    void reportTypeError(const std::string& msg, int line);
};

}  // namespace mini
