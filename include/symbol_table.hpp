#pragma once

#include "ast.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace mini {

struct Symbol {
    std::string name;
    Type type;
    int scopeLevel = 0;
    int line = 0;
};

class SymbolTable {
public:
    void enterScope();
    void exitScope();
    bool declare(const std::string& name, Type type, int line);
    std::optional<Symbol> lookup(const std::string& name) const;
    std::vector<Symbol> allSymbols() const;
    int currentScope() const { return scopeLevel_; }

private:
    int scopeLevel_ = 0;
    std::vector<std::unordered_map<std::string, Symbol>> scopes_;

    const std::unordered_map<std::string, Symbol>* findScope(const std::string& name) const;
};

}  // namespace mini
