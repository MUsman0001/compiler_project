#include "error.hpp"

#include <iostream>

namespace mini {

void ErrorReporter::error(const std::string& msg, int line, int column) {
    errors_.push_back({msg, line, column});
}

void ErrorReporter::warning(const std::string& msg, int line, int column) {
    warnings_.push_back({msg, line, column});
}

void ErrorReporter::printAll() const {
    for (const auto& e : errors_) {
        if (e.line > 0)
            std::cerr << "[error] line " << e.line << ", col " << e.column << ": " << e.message
                      << '\n';
        else
            std::cerr << "[error] " << e.message << '\n';
    }
    for (const auto& w : warnings_) {
        if (w.line > 0)
            std::cerr << "[warning] line " << w.line << ", col " << w.column << ": " << w.message
                      << '\n';
        else
            std::cerr << "[warning] " << w.message << '\n';
    }
}

void ErrorReporter::clear() {
    errors_.clear();
    warnings_.clear();
}

}  // namespace mini
