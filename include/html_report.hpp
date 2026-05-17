#pragma once

#include "ast.hpp"
#include "error.hpp"
#include "ir.hpp"
#include "symbol_table.hpp"
#include "token.hpp"

#include <memory>
#include <string>
#include <vector>

namespace mini {

struct PhaseResult {
    std::string id;
    std::string title;
    std::string subtitle;
    std::string status;  // success | error | warning | skipped
    double durationMs = 0.0;
    std::string detail;
};

struct CompileSnapshot {
    std::string sourcePath;
    std::string sourceText;
    std::vector<PhaseResult> phases;
    std::vector<Token> tokens;
    std::unique_ptr<Program> program;
    std::vector<TacInstr> ir;
    std::vector<SourceError> errors;
    bool success = false;
    int tokenCount = 0;
    int irCount = 0;
    int declCount = 0;
    int stmtCount = 0;
    std::vector<Symbol> symbols;
    std::vector<std::string> parseLog;
    std::string mermaidAst;
    std::string mermaidCfg;
    std::string firstFollowHtml;
    std::string tokenChipsHtml;
};

bool writeHtmlReport(const std::string& outputPath, const CompileSnapshot& snapshot);

}  // namespace mini
