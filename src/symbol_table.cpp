#include "symbol_table.hpp"

namespace mini {

void SymbolTable::enterScope() {
    scopeLevel_++;
    scopes_.emplace_back();
}

void SymbolTable::exitScope() {
    if (scopeLevel_ > 0) {
        scopes_.pop_back();
        scopeLevel_--;
    }
}

bool SymbolTable::declare(const std::string& name, Type type, int line) {
    if (scopes_.empty()) scopes_.emplace_back();
    auto& scope = scopes_.back();
    if (scope.count(name)) return false;
    scope[name] = Symbol{name, type, scopeLevel_, line};
    return true;
}

const std::unordered_map<std::string, Symbol>* SymbolTable::findScope(
    const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        if (it->count(name)) return &(*it);
    }
    return nullptr;
}

std::vector<Symbol> SymbolTable::allSymbols() const {
    std::vector<Symbol> out;
    for (const auto& scope : scopes_)
        for (const auto& entry : scope) out.push_back(entry.second);
    return out;
}

std::optional<Symbol> SymbolTable::lookup(const std::string& name) const {
    const auto* scope = findScope(name);
    if (!scope) return std::nullopt;
    auto it = scope->find(name);
    if (it == scope->end()) return std::nullopt;
    return it->second;
}

}  // namespace mini
