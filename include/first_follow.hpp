#pragma once

#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mini {

// Grammar symbols for documentation and LL(1) table construction.
enum class GrammarSymbol {
    Program,
    DeclList,
    Decl,
    Type,
    IdList,
    IdListPrime,
    StmtList,
    Stmt,
    ElsePart,
    Block,
    Expr,
    Lor,
    LorPrime,
    Land,
    LandPrime,
    Rel,
    RelPrime,
    Add,
    AddPrime,
    Mul,
    MulPrime,
    Unary,
    Primary,
    Epsilon
};

struct Grammar {
    static std::string symbolName(GrammarSymbol s);
    static std::vector<std::vector<GrammarSymbol>> productions(GrammarSymbol nt);
    static std::set<std::string> terminals();
    static std::set<GrammarSymbol> nonTerminals();
};

class FirstFollow {
public:
    FirstFollow();
    const std::set<std::string>& first(GrammarSymbol nt) const;
    const std::set<std::string>& follow(GrammarSymbol nt) const;
    void printTables(std::ostream& out) const;
    bool isNullable(GrammarSymbol nt) const;

private:
    std::map<GrammarSymbol, std::set<std::string>> first_;
    std::map<GrammarSymbol, std::set<std::string>> follow_;
    void compute();
};

}  // namespace mini
