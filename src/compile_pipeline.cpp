#include "compile_pipeline.hpp"

#include "lexer.hpp"
#include "parser.hpp"
#include "type_checker.hpp"
#include "visual_export.hpp"

#include <chrono>

namespace mini {

namespace {

using Clock = std::chrono::steady_clock;

double elapsedMs(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

void addPhase(CompileSnapshot& s, const std::string& id, const std::string& title,
              const std::string& subtitle, const std::string& status, double ms,
              const std::string& detail) {
    s.phases.push_back({id, title, subtitle, status, ms, detail});
}

int countStmts(const std::vector<std::unique_ptr<Stmt>>& stmts) {
    return static_cast<int>(stmts.size());
}

}  // namespace

CompileSnapshot runCompilePipeline(const std::string& sourcePath,
                                   const std::string& sourceText) {
    CompileSnapshot snap;
    snap.sourcePath = sourcePath;
    snap.sourceText = sourceText;
    snap.firstFollowHtml = buildFirstFollowHtml();

    ErrorReporter reporter;

    auto t0 = Clock::now();
    Lexer lexer(sourceText, reporter);
    snap.tokens = lexer.tokenize();
    double lexMs = elapsedMs(t0);

    for (const auto& tok : snap.tokens) {
        if (tok.kind != TokenKind::EndOfFile && tok.kind != TokenKind::Invalid)
            snap.tokenCount++;
    }

    bool lexOk = !reporter.hasErrors();
    snap.parseLog.push_back("[Lexer] Scanning source with DFA / regex rules");
    snap.parseLog.push_back("[Lexer] Keywords resolved via reserved-word table");
    addPhase(snap, "lex", "Lexical Analysis", "Scanner / Tokenizer / DFA",
             lexOk ? "success" : "error", lexMs,
             lexOk ? std::to_string(snap.tokenCount) + " tokens generated"
                   : "Lexical errors detected");
    if (lexOk) snap.tokenChipsHtml = buildTokenChipsHtml(snap.tokens);

    if (!lexOk) {
        snap.errors = reporter.errors();
        snap.success = false;
        return snap;
    }

    auto t1 = Clock::now();
    Parser parser(snap.tokens, reporter);
    snap.program = parser.parse();
    double parseMs = elapsedMs(t1);

    bool parseOk = snap.program && !reporter.hasErrors();
    snap.parseLog.push_back("[Parser] LL(1) predictive descent using FIRST/FOLLOW");
    snap.parseLog.push_back("[Parser] Productions: program -> decl_list stmt_list");
    addPhase(snap, "parse", "Syntax Analysis", "LL(1) Predictive Parser + AST",
             parseOk ? "success" : "error", parseMs,
             parseOk ? "AST constructed successfully" : "Syntax error — parse failed");
    if (parseOk && snap.program) snap.mermaidAst = buildMermaidAst(*snap.program);

    if (!parseOk) {
        snap.errors = reporter.errors();
        snap.success = false;
        return snap;
    }

    snap.declCount = static_cast<int>(snap.program->declarations.size());
    snap.stmtCount = countStmts(snap.program->statements);

    auto t2 = Clock::now();
    TypeChecker checker(reporter);
    bool semOk = checker.check(*snap.program);
    double semMs = elapsedMs(t2);
    snap.symbols = checker.symbolTable().allSymbols();
    snap.parseLog.push_back("[Semantic] Symbol table built with scoped hash maps");
    snap.parseLog.push_back("[Semantic] Type rules enforced on expressions");

    addPhase(snap, "semantic", "Semantic Analysis", "Symbol Table + Type Checker",
             semOk ? "success" : "error", semMs,
             semOk ? "All types resolved — no semantic violations"
                   : "Type / scope errors detected");

    if (!semOk) {
        snap.errors = reporter.errors();
        snap.success = false;
        return snap;
    }

    auto t3 = Clock::now();
    IRGenerator gen;
    snap.ir = gen.generate(*snap.program);
    snap.irCount = static_cast<int>(snap.ir.size());
    snap.mermaidCfg = buildMermaidCfg(snap.ir);
    double irMs = elapsedMs(t3);
    snap.parseLog.push_back("[IR] Emitted three-address code with temporaries");

    addPhase(snap, "ir", "IR Generation", "Three-Address Code (TAC)",
             "success", irMs,
             std::to_string(snap.irCount) + " intermediate instructions emitted");

    addPhase(snap, "done", "Compilation Complete", "Front-end + Middle-end pipeline",
             "success", lexMs + parseMs + semMs + irMs,
             "Ready for optimization / code generation phase");

    snap.errors = reporter.errors();
    snap.success = true;
    return snap;
}

}  // namespace mini
