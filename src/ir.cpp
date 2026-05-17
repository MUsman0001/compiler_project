#include "ir.hpp"

namespace mini {

namespace {

std::string binOpToIr(BinOp op) {
    switch (op) {
        case BinOp::Add: return "+";
        case BinOp::Sub: return "-";
        case BinOp::Mul: return "*";
        case BinOp::Div: return "/";
        case BinOp::Eq: return "==";
        case BinOp::Neq: return "!=";
        case BinOp::Lt: return "<";
        case BinOp::Le: return "<=";
        case BinOp::Gt: return ">";
        case BinOp::Ge: return ">=";
        case BinOp::And: return "&&";
        case BinOp::Or: return "||";
    }
    return "?";
}

}  // namespace

TacInstr TacInstr::assign(const std::string& r, const std::string& a) {
    return {r, "=", a, "", ""};
}

TacInstr TacInstr::bin(const std::string& r, const std::string& op, const std::string& a1,
                       const std::string& a2) {
    return {r, op, a1, a2, ""};
}

TacInstr TacInstr::unary(const std::string& r, const std::string& op, const std::string& a) {
    return {r, op, a, "", ""};
}

TacInstr TacInstr::copy(const std::string& r, const std::string& a) {
    return assign(r, a);
}

TacInstr TacInstr::goTo(const std::string& target) {
    TacInstr i;
    i.op = "goto";
    i.jumpLabel = target;
    return i;
}

TacInstr TacInstr::ifFalse(const std::string& cond, const std::string& target) {
    TacInstr i;
    i.op = "if_false";
    i.arg1 = cond;
    i.jumpLabel = target;
    return i;
}

TacInstr TacInstr::makeLabel(const std::string& name) {
    TacInstr i;
    i.op = "label";
    i.jumpLabel = name;
    return i;
}

TacInstr TacInstr::print(const std::string& a) {
    TacInstr i;
    i.op = "print";
    i.arg1 = a;
    return i;
}

std::string TacInstr::toString() const {
    if (op == "label") return jumpLabel + ":";
    if (op == "goto") return "goto " + jumpLabel;
    if (op == "if_false") return "if_false " + arg1 + " goto " + jumpLabel;
    if (op == "print") return "print " + arg1;
    if (!arg2.empty()) return result + " = " + arg1 + " " + op + " " + arg2;
    if (!arg1.empty() && op != "=") return result + " = " + op + " " + arg1;
    return result + " = " + arg1;
}

std::string IRGenerator::freshTemp() {
    return "t" + std::to_string(++tempCount_);
}

std::string IRGenerator::freshLabel() {
    return "L" + std::to_string(++labelCount_);
}

void IRGenerator::emit(TacInstr instr) { code_.push_back(std::move(instr)); }

void IRGenerator::emitLabel(const std::string& name) { emit(TacInstr::makeLabel(name)); }

std::vector<TacInstr> IRGenerator::generate(const Program& program) {
    code_.clear();
    tempCount_ = 0;
    labelCount_ = 0;
    genProgram(program);
    return code_;
}

void IRGenerator::write(std::ostream& out) const {
    for (const auto& instr : code_) out << instr.toString() << '\n';
}

void IRGenerator::genProgram(const Program& program) {
    for (const auto& stmt : program.statements) genStmt(*stmt);
}

void IRGenerator::genStmt(const Stmt& stmt) {
    switch (stmt.tag) {
        case Stmt::Tag::Assign: {
            std::string val = genExpr(*stmt.assign.value);
            emit(TacInstr::copy(stmt.assign.name, val));
            break;
        }
        case Stmt::Tag::If: {
            std::string cond = genExpr(*stmt.ifStmt.condition);
            std::string elseLabel = freshLabel();
            std::string endLabel = freshLabel();
            if (stmt.ifStmt.elseBranch) {
                emit(TacInstr::ifFalse(cond, elseLabel));
            } else {
                emit(TacInstr::ifFalse(cond, endLabel));
            }
            genStmt(*stmt.ifStmt.thenBranch);
            if (stmt.ifStmt.elseBranch) {
                emit(TacInstr::goTo(endLabel));
                emitLabel(elseLabel);
                genStmt(*stmt.ifStmt.elseBranch);
                emitLabel(endLabel);
            } else {
                emitLabel(endLabel);
            }
            break;
        }
        case Stmt::Tag::While: {
            std::string start = freshLabel();
            std::string end = freshLabel();
            emitLabel(start);
            std::string cond = genExpr(*stmt.whileStmt.condition);
            emit(TacInstr::ifFalse(cond, end));
            genStmt(*stmt.whileStmt.body);
            emit(TacInstr::goTo(start));
            emitLabel(end);
            break;
        }
        case Stmt::Tag::Block:
            for (const auto& s : stmt.block.statements) genStmt(*s);
            break;
        case Stmt::Tag::Print: {
            std::string val = genExpr(*stmt.print.value);
            emit(TacInstr::print(val));
            break;
        }
    }
}

std::string IRGenerator::genExpr(const Expr& expr) {
    std::string t = freshTemp();
    return genExprInto(expr, t);
}

std::string IRGenerator::genExprInto(const Expr& expr, const std::string& target) {
    switch (expr.tag) {
        case Expr::Tag::IntLit:
            emit(TacInstr::copy(target, std::to_string(expr.intLit.value)));
            return target;
        case Expr::Tag::BoolLit:
            emit(TacInstr::copy(target, expr.boolLit.value ? "1" : "0"));
            return target;
        case Expr::Tag::Id:
            emit(TacInstr::copy(target, expr.id.name));
            return target;
        case Expr::Tag::Unary: {
            std::string op = (expr.unary.op == UnaryOp::Neg) ? "-" : "!";
            std::string operand = genExpr(*expr.unary.operand);
            emit(TacInstr::unary(target, op, operand));
            return target;
        }
        case Expr::Tag::Bin: {
            std::string left = genExpr(*expr.bin.left);
            std::string right = genExpr(*expr.bin.right);
            emit(TacInstr::bin(target, binOpToIr(expr.bin.op), left, right));
            return target;
        }
    }
    return target;
}

}  // namespace mini
