#include "visual_export.hpp"

#include "token.hpp"

#include <sstream>
#include <unordered_map>

namespace mini {

namespace {

const char* binOpLabel(BinOp op) {
    switch (op) {
        case BinOp::Add: return "add";
        case BinOp::Sub: return "sub";
        case BinOp::Mul: return "mul";
        case BinOp::Div: return "div";
        case BinOp::Eq: return "eq";
        case BinOp::Neq: return "neq";
        case BinOp::Lt: return "lt";
        case BinOp::Le: return "le";
        case BinOp::Gt: return "gt";
        case BinOp::Ge: return "ge";
        case BinOp::And: return "and";
        case BinOp::Or: return "or";
    }
    return "?";
}

std::string mermaidEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"' || c == '\n' || c == '\r' || c == '[' || c == ']' || c == '(' || c == ')')
            continue;
        if (c == '>') {
            out += " gt ";
            continue;
        }
        if (c == '<') {
            out += " lt ";
            continue;
        }
        out += c;
    }
    if (out.size() > 36) out = out.substr(0, 33) + "...";
    return out;
}

class MermaidAstBuilder {
public:
    explicit MermaidAstBuilder(std::ostringstream& os) : os_(os) {}

    std::string node(const std::string& label) {
        std::string id = "n" + std::to_string(++id_);
        os_ << "  " << id << "[\"" << mermaidEscape(label) << "\"]\n";
        return id;
    }

    void edge(const std::string& from, const std::string& to) {
        if (!from.empty() && !to.empty()) os_ << "  " << from << " --> " << to << "\n";
    }

private:
    std::ostringstream& os_;
    int id_ = 0;
};

std::string mermaidExpr(MermaidAstBuilder& b, const Expr& e);
void mermaidStmt(MermaidAstBuilder& b, const std::string& parent, const Stmt& s);

std::string mermaidExpr(MermaidAstBuilder& b, const Expr& e) {
    switch (e.tag) {
        case Expr::Tag::IntLit:
            return b.node("IntLit " + std::to_string(e.intLit.value));
        case Expr::Tag::BoolLit:
            return b.node(std::string("BoolLit ") + (e.boolLit.value ? "true" : "false"));
        case Expr::Tag::Id:
            return b.node("Id " + e.id.name);
        case Expr::Tag::Bin: {
            std::string id = b.node(std::string("Bin ") + binOpLabel(e.bin.op));
            std::string l = mermaidExpr(b, *e.bin.left);
            std::string r = mermaidExpr(b, *e.bin.right);
            b.edge(id, l);
            b.edge(id, r);
            return id;
        }
        case Expr::Tag::Unary: {
            std::string id = b.node(std::string("Unary ") + (e.unary.op == UnaryOp::Neg ? "-" : "!"));
            std::string c = mermaidExpr(b, *e.unary.operand);
            b.edge(id, c);
            return id;
        }
    }
    return b.node("?");
}

void mermaidStmt(MermaidAstBuilder& b, const std::string& parent, const Stmt& s) {
    switch (s.tag) {
        case Stmt::Tag::Assign: {
            std::string id = b.node("Assign " + s.assign.name);
            b.edge(parent, id);
            std::string v = mermaidExpr(b, *s.assign.value);
            b.edge(id, v);
            break;
        }
        case Stmt::Tag::If: {
            std::string id = b.node("If");
            b.edge(parent, id);
            std::string c = mermaidExpr(b, *s.ifStmt.condition);
            b.edge(id, c);
            if (s.ifStmt.thenBranch) mermaidStmt(b, id, *s.ifStmt.thenBranch);
            if (s.ifStmt.elseBranch) mermaidStmt(b, id, *s.ifStmt.elseBranch);
            break;
        }
        case Stmt::Tag::While: {
            std::string id = b.node("While");
            b.edge(parent, id);
            std::string c = mermaidExpr(b, *s.whileStmt.condition);
            b.edge(id, c);
            mermaidStmt(b, id, *s.whileStmt.body);
            break;
        }
        case Stmt::Tag::Block: {
            std::string id = b.node("Block");
            b.edge(parent, id);
            for (const auto& st : s.block.statements) mermaidStmt(b, id, *st);
            break;
        }
        case Stmt::Tag::Print: {
            std::string id = b.node("Print");
            b.edge(parent, id);
            std::string v = mermaidExpr(b, *s.print.value);
            b.edge(id, v);
            break;
        }
    }
}

}  // namespace

std::string buildMermaidAst(const Program& program) {
    std::ostringstream os;
    os << "flowchart TB\n";
    MermaidAstBuilder b(os);
    std::string root = b.node("Program");
    std::string decls = b.node("Declarations");
    b.edge(root, decls);
    for (const auto& d : program.declarations) {
        std::string label = d.type.toString();
        for (size_t i = 0; i < d.names.size(); ++i) {
            if (i) label += ",";
            label += " " + d.names[i];
        }
        b.edge(decls, b.node(label));
    }
    std::string stmts = b.node("Statements");
    b.edge(root, stmts);
    for (const auto& st : program.statements) mermaidStmt(b, stmts, *st);
    return os.str();
}

std::string buildMermaidCfg(const std::vector<TacInstr>& ir) {
    if (ir.empty()) return "flowchart TD\n  E[Empty IR]";
    std::ostringstream os;
    os << "flowchart TD\n";
    std::unordered_map<std::string, size_t> labelIndex;
    for (size_t i = 0; i < ir.size(); ++i)
        if (ir[i].op == "label") labelIndex[ir[i].jumpLabel] = i;

    for (size_t i = 0; i < ir.size(); ++i) {
        os << "  B" << i << "[\"" << mermaidEscape(ir[i].toString()) << "\"]\n";
        const auto& ins = ir[i];
        if (ins.op == "goto") {
            auto it = labelIndex.find(ins.jumpLabel);
            if (it != labelIndex.end()) os << "  B" << i << " --> B" << it->second << "\n";
        } else if (ins.op == "if_false") {
            auto it = labelIndex.find(ins.jumpLabel);
            if (it != labelIndex.end()) os << "  B" << i << " --> B" << it->second << "\n";
            if (i + 1 < ir.size()) os << "  B" << i << " --> B" << (i + 1) << "\n";
        } else if (ins.op != "label" && i + 1 < ir.size()) {
            os << "  B" << i << " --> B" << (i + 1) << "\n";
        }
    }
    return os.str();
}

std::string buildFirstFollowHtml() {
    FirstFollow ff;
    std::ostringstream os;
    os << "<pre class=\"grammar-pre\">";
    os << "=== FIRST sets (LL(1) grammar) ===\n\n";
    for (const auto& nt : Grammar::nonTerminals()) {
        os << Grammar::symbolName(nt) << " : { ";
        bool first = true;
        for (const auto& sym : ff.first(nt)) {
            if (!first) os << ", ";
            os << sym;
            first = false;
        }
        os << " }\n";
    }
    os << "\n=== FOLLOW sets ===\n\n";
    for (const auto& nt : Grammar::nonTerminals()) {
        os << Grammar::symbolName(nt) << " : { ";
        bool first = true;
        for (const auto& sym : ff.follow(nt)) {
            if (!first) os << ", ";
            os << sym;
            first = false;
        }
        os << " }\n";
    }
    os << "</pre>";
    return os.str();
}

std::string buildTokenChipsHtml(const std::vector<Token>& tokens) {
    std::ostringstream os;
    os << "<" << "div" << " class=\"chips\">";
    int shown = 0;
    for (const auto& t : tokens) {
        if (t.kind == TokenKind::EndOfFile || t.kind == TokenKind::Invalid) continue;
        os << "<span class=\"chip\"><span class=\"chip-kind\">" << t.kindName() << "</span>";
        os << "<span class=\"chip-lex\">" << t.lexeme << "</span></span>";
        if (++shown >= 60) break;
    }
    os << "</div>";
    return os.str();
}

}  // namespace mini
