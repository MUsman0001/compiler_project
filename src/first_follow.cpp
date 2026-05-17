#include "first_follow.hpp"

#include <algorithm>

namespace mini {

namespace {

std::string term(const char* t) { return t; }

bool isEpsilon(const std::vector<GrammarSymbol>& prod) {
    return prod.size() == 1 && prod[0] == GrammarSymbol::Epsilon;
}

}  // namespace

std::string Grammar::symbolName(GrammarSymbol s) {
    switch (s) {
        case GrammarSymbol::Program: return "Program";
        case GrammarSymbol::DeclList: return "DeclList";
        case GrammarSymbol::Decl: return "Decl";
        case GrammarSymbol::Type: return "Type";
        case GrammarSymbol::IdList: return "IdList";
        case GrammarSymbol::IdListPrime: return "IdList'";
        case GrammarSymbol::StmtList: return "StmtList";
        case GrammarSymbol::Stmt: return "Stmt";
        case GrammarSymbol::ElsePart: return "ElsePart";
        case GrammarSymbol::Block: return "Block";
        case GrammarSymbol::Expr: return "Expr";
        case GrammarSymbol::Lor: return "Lor";
        case GrammarSymbol::LorPrime: return "Lor'";
        case GrammarSymbol::Land: return "Land";
        case GrammarSymbol::LandPrime: return "Land'";
        case GrammarSymbol::Rel: return "Rel";
        case GrammarSymbol::RelPrime: return "Rel'";
        case GrammarSymbol::Add: return "Add";
        case GrammarSymbol::AddPrime: return "Add'";
        case GrammarSymbol::Mul: return "Mul";
        case GrammarSymbol::MulPrime: return "Mul'";
        case GrammarSymbol::Unary: return "Unary";
        case GrammarSymbol::Primary: return "Primary";
        case GrammarSymbol::Epsilon: return "ε";
    }
    return "?";
}

std::set<std::string> Grammar::terminals() {
    return {"int", "bool", "if", "else", "while", "print", "ID", "INT_LIT",
            "=", "+", "-", "*", "/", "==", "!=", "<", "<=", ">", ">=",
            "&&", "||", "!", "(", ")", "{", "}", ",", ";", "$"};
}

std::set<GrammarSymbol> Grammar::nonTerminals() {
    return {GrammarSymbol::Program,    GrammarSymbol::DeclList,
            GrammarSymbol::Decl,       GrammarSymbol::Type,
            GrammarSymbol::IdList,     GrammarSymbol::IdListPrime,
            GrammarSymbol::StmtList,   GrammarSymbol::Stmt,
            GrammarSymbol::ElsePart,   GrammarSymbol::Block,
            GrammarSymbol::Expr,       GrammarSymbol::Lor,
            GrammarSymbol::LorPrime,   GrammarSymbol::Land,
            GrammarSymbol::LandPrime,  GrammarSymbol::Rel,
            GrammarSymbol::RelPrime,   GrammarSymbol::Add,
            GrammarSymbol::AddPrime,   GrammarSymbol::Mul,
            GrammarSymbol::MulPrime,   GrammarSymbol::Unary,
            GrammarSymbol::Primary};
}

std::vector<std::vector<GrammarSymbol>> Grammar::productions(GrammarSymbol nt) {
    using S = GrammarSymbol;
    switch (nt) {
        case S::Program:
            return {{S::DeclList, S::StmtList}};
        case S::DeclList:
            return {{S::Decl, S::DeclList}, {S::Epsilon}};
        case S::Decl:
            return {{S::Type, S::IdList, S::Epsilon}};  // ';' is terminal in docs
        case S::Type:
            return {{S::Epsilon}};  // placeholders; real FIRST uses int/bool terminals
        case S::StmtList:
            return {{S::Stmt, S::StmtList}, {S::Epsilon}};
        case S::Stmt:
            return {{S::Epsilon}};
        case S::ElsePart:
            return {{S::Epsilon}};
        default:
            break;
    }
    return {};
}

FirstFollow::FirstFollow() { compute(); }

bool FirstFollow::isNullable(GrammarSymbol nt) const {
    auto it = first_.find(nt);
    if (it == first_.end()) return false;
    return it->second.count("ε") > 0;
}

const std::set<std::string>& FirstFollow::first(GrammarSymbol nt) const {
    static const std::set<std::string> empty;
    auto it = first_.find(nt);
    return it != first_.end() ? it->second : empty;
}

const std::set<std::string>& FirstFollow::follow(GrammarSymbol nt) const {
    static const std::set<std::string> empty;
    auto it = follow_.find(nt);
    return it != follow_.end() ? it->second : empty;
}

void FirstFollow::compute() {
    // Hand-computed FIRST/FOLLOW for the MiniLang LL(1) grammar (matches parser.cpp).
    first_[GrammarSymbol::Program] = {term("int"), term("bool"), term("if"), term("while"),
                                      term("print"), term("ID"), term("{"), term("ε")};
    first_[GrammarSymbol::DeclList] = {term("int"), term("bool"), term("ε")};
    first_[GrammarSymbol::Decl] = {term("int"), term("bool")};
    first_[GrammarSymbol::Type] = {term("int"), term("bool")};
    first_[GrammarSymbol::IdList] = {term("ID")};
    first_[GrammarSymbol::IdListPrime] = {term(","), term("ε")};
    first_[GrammarSymbol::StmtList] = {term("if"), term("while"), term("print"), term("ID"),
                                       term("{"), term("ε")};
    first_[GrammarSymbol::Stmt] = {term("if"), term("while"), term("print"), term("ID"),
                                   term("{")};
    first_[GrammarSymbol::ElsePart] = {term("else"), term("ε")};
    first_[GrammarSymbol::Block] = {term("{")};
    first_[GrammarSymbol::Expr] = {term("INT_LIT"), term("true"), term("false"), term("ID"),
                                   term("("), term("!"), term("-")};
    first_[GrammarSymbol::Lor] = first_[GrammarSymbol::Expr];
    first_[GrammarSymbol::LorPrime] = {term("||"), term("ε")};
    first_[GrammarSymbol::Land] = first_[GrammarSymbol::Expr];
    first_[GrammarSymbol::LandPrime] = {term("&&"), term("ε")};
    first_[GrammarSymbol::Rel] = first_[GrammarSymbol::Expr];
    first_[GrammarSymbol::RelPrime] = {term("=="), term("!="), term("<"),
                                       term("<="), term(">"), term(">="), term("ε")};
    first_[GrammarSymbol::Add] = first_[GrammarSymbol::Expr];
    first_[GrammarSymbol::AddPrime] = {term("+"), term("-"), term("ε")};
    first_[GrammarSymbol::Mul] = first_[GrammarSymbol::Expr];
    first_[GrammarSymbol::MulPrime] = {term("*"), term("/"), term("ε")};
    first_[GrammarSymbol::Unary] = {term("!"), term("-"), term("INT_LIT"), term("true"),
                                      term("false"), term("ID"), term("(")};
    first_[GrammarSymbol::Primary] = {term("INT_LIT"), term("true"), term("false"), term("ID"),
                                      term("(")};

    follow_[GrammarSymbol::Program] = {term("$")};
    follow_[GrammarSymbol::DeclList] = {term("if"), term("while"), term("print"), term("ID"),
                                        term("{"), term("$")};
    follow_[GrammarSymbol::Decl] = follow_[GrammarSymbol::DeclList];
    follow_[GrammarSymbol::Type] = {term("ID")};
    follow_[GrammarSymbol::IdList] = {term(";")};
    follow_[GrammarSymbol::IdListPrime] = {term(";")};
    follow_[GrammarSymbol::StmtList] = {term("}"), term("$")};
    follow_[GrammarSymbol::Stmt] = follow_[GrammarSymbol::StmtList];
    follow_[GrammarSymbol::ElsePart] = {term("if"), term("while"), term("print"), term("ID"),
                                        term("{"), term("}"), term("$")};
    follow_[GrammarSymbol::Block] = follow_[GrammarSymbol::Stmt];
    follow_[GrammarSymbol::Expr] = {term(")"), term(";")};
    follow_[GrammarSymbol::Lor] = follow_[GrammarSymbol::Expr];
    follow_[GrammarSymbol::LorPrime] = follow_[GrammarSymbol::Expr];
    follow_[GrammarSymbol::Land] = follow_[GrammarSymbol::LorPrime];
    follow_[GrammarSymbol::LandPrime] = follow_[GrammarSymbol::LorPrime];
    follow_[GrammarSymbol::Rel] = follow_[GrammarSymbol::LandPrime];
    follow_[GrammarSymbol::RelPrime] = follow_[GrammarSymbol::LandPrime];
    follow_[GrammarSymbol::Add] = follow_[GrammarSymbol::RelPrime];
    follow_[GrammarSymbol::AddPrime] = follow_[GrammarSymbol::RelPrime];
    follow_[GrammarSymbol::Mul] = follow_[GrammarSymbol::AddPrime];
    follow_[GrammarSymbol::MulPrime] = follow_[GrammarSymbol::AddPrime];
    follow_[GrammarSymbol::Unary] = follow_[GrammarSymbol::MulPrime];
    follow_[GrammarSymbol::Primary] = follow_[GrammarSymbol::Unary];
}

void FirstFollow::printTables(std::ostream& out) const {
    out << "=== FIRST sets ===\n";
    for (const auto& nt : Grammar::nonTerminals()) {
        out << Grammar::symbolName(nt) << " : { ";
        bool sep = false;
        for (const auto& sym : first(nt)) {
            if (sep) out << ", ";
            out << sym;
            sep = true;
        }
        out << " }\n";
    }
    out << "\n=== FOLLOW sets ===\n";
    for (const auto& nt : Grammar::nonTerminals()) {
        out << Grammar::symbolName(nt) << " : { ";
        bool sep = false;
        for (const auto& sym : follow(nt)) {
            if (sep) out << ", ";
            out << sym;
            sep = true;
        }
        out << " }\n";
    }
}

}  // namespace mini
