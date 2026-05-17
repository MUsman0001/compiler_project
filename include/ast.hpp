#pragma once

#include <memory>
#include <string>
#include <vector>

namespace mini {

enum class TypeKind { Int, Bool, Void, Error };

struct Type {
    TypeKind kind = TypeKind::Error;
    static Type Int() { return {TypeKind::Int}; }
    static Type Bool() { return {TypeKind::Bool}; }
    static Type Void() { return {TypeKind::Void}; }
    static Type Error() { return {TypeKind::Error}; }
    std::string toString() const;
};

enum class BinOp {
    Add, Sub, Mul, Div,
    Eq, Neq, Lt, Le, Gt, Ge,
    And, Or
};

enum class UnaryOp { Neg, Not };

struct Expr;
struct Stmt;
struct Decl;

struct IntLitExpr {
    int value = 0;
    int line = 0;
};

struct BoolLitExpr {
    bool value = false;
    int line = 0;
};

struct IdExpr {
    std::string name;
    int line = 0;
};

struct BinExpr {
    BinOp op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    int line = 0;
};

struct UnaryExpr {
    UnaryOp op;
    std::unique_ptr<Expr> operand;
    int line = 0;
};

struct Expr {
    enum class Tag { IntLit, BoolLit, Id, Bin, Unary } tag = Tag::IntLit;
    Type inferredType = Type::Error();
    int line = 0;

    IntLitExpr intLit;
    BoolLitExpr boolLit;
    IdExpr id;
    BinExpr bin;
    UnaryExpr unary;

    static std::unique_ptr<Expr> makeInt(int v, int line);
    static std::unique_ptr<Expr> makeBool(bool v, int line);
    static std::unique_ptr<Expr> makeId(std::string name, int line);
    static std::unique_ptr<Expr> makeBin(BinOp op, std::unique_ptr<Expr> l,
                                         std::unique_ptr<Expr> r, int line);
    static std::unique_ptr<Expr> makeUnary(UnaryOp op, std::unique_ptr<Expr> o, int line);
};

struct AssignStmt {
    std::string name;
    std::unique_ptr<Expr> value;
    int line = 0;
};

struct IfStmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;
    int line = 0;
};

struct WhileStmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> body;
    int line = 0;
};

struct BlockStmt {
    std::vector<std::unique_ptr<Stmt>> statements;
    int line = 0;
};

struct PrintStmt {
    std::unique_ptr<Expr> value;
    int line = 0;
};

struct Stmt {
    enum class Tag { Assign, If, While, Block, Print } tag = Tag::Assign;
    int line = 0;

    AssignStmt assign;
    IfStmt ifStmt;
    WhileStmt whileStmt;
    BlockStmt block;
    PrintStmt print;

    static std::unique_ptr<Stmt> makeAssign(std::string name, std::unique_ptr<Expr> v, int line);
    static std::unique_ptr<Stmt> makeIf(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> thenS,
                                        std::unique_ptr<Stmt> elseS, int line);
    static std::unique_ptr<Stmt> makeWhile(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> body,
                                           int line);
    static std::unique_ptr<Stmt> makeBlock(std::vector<std::unique_ptr<Stmt>> stmts, int line);
    static std::unique_ptr<Stmt> makePrint(std::unique_ptr<Expr> v, int line);
};

struct Decl {
    Type type;
    std::vector<std::string> names;
    int line = 0;
};

struct Program {
    std::vector<Decl> declarations;
    std::vector<std::unique_ptr<Stmt>> statements;
};

std::string exprToString(const Expr& e, int indent = 0);
std::string stmtToString(const Stmt& s, int indent = 0);
std::string programToString(const Program& p);

}  // namespace mini
