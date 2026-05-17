#include "ast.hpp"

#include <sstream>

namespace mini {

std::string Type::toString() const {
    switch (kind) {
        case TypeKind::Int: return "int";
        case TypeKind::Bool: return "bool";
        case TypeKind::Void: return "void";
        case TypeKind::Error: return "error";
    }
    return "?";
}

std::unique_ptr<Expr> Expr::makeBool(bool v, int line) {
    auto e = std::make_unique<Expr>();
    e->tag = Tag::BoolLit;
    e->line = line;
    e->boolLit.value = v;
    e->boolLit.line = line;
    e->inferredType = Type::Bool();
    return e;
}

std::unique_ptr<Expr> Expr::makeInt(int v, int line) {
    auto e = std::make_unique<Expr>();
    e->tag = Tag::IntLit;
    e->line = line;
    e->intLit.value = v;
    e->intLit.line = line;
    e->inferredType = Type::Int();
    return e;
}

std::unique_ptr<Expr> Expr::makeId(std::string name, int line) {
    auto e = std::make_unique<Expr>();
    e->tag = Tag::Id;
    e->line = line;
    e->id.name = std::move(name);
    e->id.line = line;
    return e;
}

std::unique_ptr<Expr> Expr::makeBin(BinOp op, std::unique_ptr<Expr> l,
                                    std::unique_ptr<Expr> r, int line) {
    auto e = std::make_unique<Expr>();
    e->tag = Tag::Bin;
    e->line = line;
    e->bin.op = op;
    e->bin.left = std::move(l);
    e->bin.right = std::move(r);
    e->bin.line = line;
    return e;
}

std::unique_ptr<Expr> Expr::makeUnary(UnaryOp op, std::unique_ptr<Expr> o, int line) {
    auto e = std::make_unique<Expr>();
    e->tag = Tag::Unary;
    e->line = line;
    e->unary.op = op;
    e->unary.operand = std::move(o);
    e->unary.line = line;
    return e;
}

std::unique_ptr<Stmt> Stmt::makeAssign(std::string name, std::unique_ptr<Expr> v, int line) {
    auto s = std::make_unique<Stmt>();
    s->tag = Tag::Assign;
    s->line = line;
    s->assign.name = std::move(name);
    s->assign.value = std::move(v);
    s->assign.line = line;
    return s;
}

std::unique_ptr<Stmt> Stmt::makeIf(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> thenS,
                                   std::unique_ptr<Stmt> elseS, int line) {
    auto s = std::make_unique<Stmt>();
    s->tag = Tag::If;
    s->line = line;
    s->ifStmt.condition = std::move(cond);
    s->ifStmt.thenBranch = std::move(thenS);
    s->ifStmt.elseBranch = std::move(elseS);
    s->ifStmt.line = line;
    return s;
}

std::unique_ptr<Stmt> Stmt::makeWhile(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> body,
                                      int line) {
    auto s = std::make_unique<Stmt>();
    s->tag = Tag::While;
    s->line = line;
    s->whileStmt.condition = std::move(cond);
    s->whileStmt.body = std::move(body);
    s->whileStmt.line = line;
    return s;
}

std::unique_ptr<Stmt> Stmt::makeBlock(std::vector<std::unique_ptr<Stmt>> stmts, int line) {
    auto s = std::make_unique<Stmt>();
    s->tag = Tag::Block;
    s->line = line;
    s->block.statements = std::move(stmts);
    s->block.line = line;
    return s;
}

std::unique_ptr<Stmt> Stmt::makePrint(std::unique_ptr<Expr> v, int line) {
    auto s = std::make_unique<Stmt>();
    s->tag = Tag::Print;
    s->line = line;
    s->print.value = std::move(v);
    s->print.line = line;
    return s;
}

namespace {

std::string indentStr(int n) {
    return std::string(static_cast<size_t>(n * 2), ' ');
}

const char* binOpName(BinOp op) {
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

std::string exprToString(const Expr& e, int indent) {
    std::ostringstream os;
    std::string pad = indentStr(indent);
    switch (e.tag) {
        case Expr::Tag::IntLit:
            os << pad << "IntLit(" << e.intLit.value << ")";
            break;
        case Expr::Tag::BoolLit:
            os << pad << "BoolLit(" << (e.boolLit.value ? "true" : "false") << ")";
            break;
        case Expr::Tag::Id:
            os << pad << "Id(" << e.id.name << ")";
            break;
        case Expr::Tag::Bin:
            os << pad << "Bin(" << binOpName(e.bin.op) << ")\n";
            os << exprToString(*e.bin.left, indent + 1) << '\n';
            os << exprToString(*e.bin.right, indent + 1);
            break;
        case Expr::Tag::Unary:
            os << pad << "Unary(" << (e.unary.op == UnaryOp::Neg ? "-" : "!") << ")\n";
            os << exprToString(*e.unary.operand, indent + 1);
            break;
    }
    return os.str();
}

std::string stmtToString(const Stmt& s, int indent) {
    std::ostringstream os;
    std::string pad = indentStr(indent);
    switch (s.tag) {
        case Stmt::Tag::Assign:
            os << pad << "Assign(" << s.assign.name << ")\n";
            os << exprToString(*s.assign.value, indent + 1);
            break;
        case Stmt::Tag::If:
            os << pad << "If\n";
            os << exprToString(*s.ifStmt.condition, indent + 1) << '\n';
            os << stmtToString(*s.ifStmt.thenBranch, indent + 1);
            if (s.ifStmt.elseBranch)
                os << '\n' << stmtToString(*s.ifStmt.elseBranch, indent + 1);
            break;
        case Stmt::Tag::While:
            os << pad << "While\n";
            os << exprToString(*s.whileStmt.condition, indent + 1) << '\n';
            os << stmtToString(*s.whileStmt.body, indent + 1);
            break;
        case Stmt::Tag::Block:
            os << pad << "Block\n";
            for (const auto& st : s.block.statements) {
                os << stmtToString(*st, indent + 1) << '\n';
            }
            break;
        case Stmt::Tag::Print:
            os << pad << "Print\n";
            os << exprToString(*s.print.value, indent + 1);
            break;
    }
    return os.str();
}

std::string programToString(const Program& p) {
    std::ostringstream os;
    os << "Program\n  Declarations:\n";
    for (const auto& d : p.declarations) {
        os << "    " << d.type.toString() << " ";
        for (size_t i = 0; i < d.names.size(); ++i) {
            if (i) os << ", ";
            os << d.names[i];
        }
        os << '\n';
    }
    os << "  Statements:\n";
    for (const auto& st : p.statements) {
        os << stmtToString(*st, 2) << '\n';
    }
    return os.str();
}

}  // namespace mini
