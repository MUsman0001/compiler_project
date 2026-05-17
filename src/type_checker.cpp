#include "type_checker.hpp"

namespace mini {

TypeChecker::TypeChecker(ErrorReporter& reporter) : reporter_(reporter) {}

void TypeChecker::reportTypeError(const std::string& msg, int line) {
    reporter_.error(msg, line, 0);
}

void TypeChecker::checkDecls(Program& program) {
    for (auto& decl : program.declarations) {
        for (const auto& name : decl.names) {
            if (!symbols_.declare(name, decl.type, decl.line)) {
                reportTypeError("duplicate declaration of '" + name + "'", decl.line);
            }
        }
    }
}

bool TypeChecker::check(Program& program) {
    checkDecls(program);
    if (reporter_.hasErrors()) return false;
    for (auto& stmt : program.statements) {
        checkStmt(*stmt);
    }
    return !reporter_.hasErrors();
}

void TypeChecker::checkStmt(Stmt& stmt) {
    switch (stmt.tag) {
        case Stmt::Tag::Assign: {
            auto sym = symbols_.lookup(stmt.assign.name);
            if (!sym) {
                reportTypeError("use of undeclared variable '" + stmt.assign.name + "'",
                                stmt.assign.line);
                return;
            }
            Type rhs = checkExpr(*stmt.assign.value);
            if (rhs.kind == TypeKind::Error) return;
            if (sym->type.kind != rhs.kind) {
                reportTypeError("type mismatch in assignment to '" + stmt.assign.name +
                                    "': expected " + sym->type.toString() + ", got " +
                                    rhs.toString(),
                                stmt.assign.line);
            }
            break;
        }
        case Stmt::Tag::If: {
            Type cond = checkExpr(*stmt.ifStmt.condition);
            if (cond.kind != TypeKind::Bool && cond.kind != TypeKind::Error) {
                reportTypeError("if condition must be bool", stmt.ifStmt.line);
            }
            checkStmt(*stmt.ifStmt.thenBranch);
            if (stmt.ifStmt.elseBranch) checkStmt(*stmt.ifStmt.elseBranch);
            break;
        }
        case Stmt::Tag::While: {
            Type cond = checkExpr(*stmt.whileStmt.condition);
            if (cond.kind != TypeKind::Bool && cond.kind != TypeKind::Error) {
                reportTypeError("while condition must be bool", stmt.whileStmt.line);
            }
            checkStmt(*stmt.whileStmt.body);
            break;
        }
        case Stmt::Tag::Block:
            symbols_.enterScope();
            for (auto& s : stmt.block.statements) checkStmt(*s);
            symbols_.exitScope();
            break;
        case Stmt::Tag::Print:
            checkExpr(*stmt.print.value);
            break;
    }
}

Type TypeChecker::checkUnary(UnaryOp op, Expr& operand, int line) {
    Type t = checkExpr(operand);
    if (t.kind == TypeKind::Error) return Type::Error();
    if (op == UnaryOp::Neg) {
        if (t.kind != TypeKind::Int) {
            reportTypeError("unary '-' requires int operand", line);
            return Type::Error();
        }
        return Type::Int();
    }
    if (t.kind != TypeKind::Bool) {
        reportTypeError("unary '!' requires bool operand", line);
        return Type::Error();
    }
    return Type::Bool();
}

Type TypeChecker::checkBin(BinOp op, Expr& left, Expr& right, int line) {
    Type lt = checkExpr(left);
    Type rt = checkExpr(right);
    if (lt.kind == TypeKind::Error || rt.kind == TypeKind::Error) return Type::Error();

    switch (op) {
        case BinOp::Add:
        case BinOp::Sub:
        case BinOp::Mul:
        case BinOp::Div:
            if (lt.kind != TypeKind::Int || rt.kind != TypeKind::Int) {
                reportTypeError("arithmetic operators require int operands", line);
                return Type::Error();
            }
            return Type::Int();
        case BinOp::Eq:
        case BinOp::Neq:
        case BinOp::Lt:
        case BinOp::Le:
        case BinOp::Gt:
        case BinOp::Ge:
            if (lt.kind != rt.kind || (lt.kind != TypeKind::Int && lt.kind != TypeKind::Bool)) {
                reportTypeError("comparison requires operands of the same scalar type", line);
                return Type::Error();
            }
            return Type::Bool();
        case BinOp::And:
        case BinOp::Or:
            if (lt.kind != TypeKind::Bool || rt.kind != TypeKind::Bool) {
                reportTypeError("logical operators require bool operands", line);
                return Type::Error();
            }
            return Type::Bool();
    }
    return Type::Error();
}

Type TypeChecker::checkExpr(Expr& expr) {
    Type result;
    switch (expr.tag) {
        case Expr::Tag::IntLit:
            result = Type::Int();
            break;
        case Expr::Tag::BoolLit:
            result = Type::Bool();
            break;
        case Expr::Tag::Id: {
            auto sym = symbols_.lookup(expr.id.name);
            if (!sym) {
                reportTypeError("use of undeclared variable '" + expr.id.name + "'",
                                expr.id.line);
                result = Type::Error();
            } else {
                result = sym->type;
            }
            break;
        }
        case Expr::Tag::Bin:
            result = checkBin(expr.bin.op, *expr.bin.left, *expr.bin.right, expr.bin.line);
            break;
        case Expr::Tag::Unary:
            result = checkUnary(expr.unary.op, *expr.unary.operand, expr.unary.line);
            break;
    }
    expr.inferredType = result;
    return result;
}

}  // namespace mini
