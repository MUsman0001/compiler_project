#include "html_report.hpp"

#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace mini {

namespace {

std::string escapeHtml(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c; break;
        }
    }
    return out;
}

const char* binOpLabel(BinOp op) {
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

void appendExprHtml(std::ostringstream& os, const Expr& e);
void appendStmtHtml(std::ostringstream& os, const Stmt& s);

void appendStmtHtml(std::ostringstream& os, const Stmt& s) {
    os << "<li class=\"ast-node\"><div class=\"ast-label stmt\">";
    switch (s.tag) {
        case Stmt::Tag::Assign:
            os << "Assign <span class=\"ast-val\">" << escapeHtml(s.assign.name) << "</span>";
            os << "<ul class=\"ast-children\">";
            appendExprHtml(os, *s.assign.value);
            os << "</ul>";
            break;
        case Stmt::Tag::If:
            os << "If";
            os << "<ul class=\"ast-children\"><li class=\"ast-node\"><div class=\"ast-label\">cond</div><ul>";
            appendExprHtml(os, *s.ifStmt.condition);
            os << "</ul></li><li class=\"ast-node\"><div class=\"ast-label\">then</div><ul>";
            appendStmtHtml(os, *s.ifStmt.thenBranch);
            os << "</ul></li>";
            if (s.ifStmt.elseBranch) {
                os << "<li class=\"ast-node\"><div class=\"ast-label\">else</div><ul>";
                appendStmtHtml(os, *s.ifStmt.elseBranch);
                os << "</ul></li>";
            }
            os << "</ul>";
            break;
        case Stmt::Tag::While:
            os << "While<ul class=\"ast-children\">";
            appendExprHtml(os, *s.whileStmt.condition);
            appendStmtHtml(os, *s.whileStmt.body);
            os << "</ul>";
            break;
        case Stmt::Tag::Block:
            os << "Block<ul class=\"ast-children\">";
            for (const auto& st : s.block.statements) appendStmtHtml(os, *st);
            os << "</ul>";
            break;
        case Stmt::Tag::Print:
            os << "Print<ul class=\"ast-children\">";
            appendExprHtml(os, *s.print.value);
            os << "</ul>";
            break;
    }
    os << "</div></li>";
}

void appendExprHtml(std::ostringstream& os, const Expr& e) {
    os << "<li class=\"ast-node\"><div class=\"ast-label expr\">";
    switch (e.tag) {
        case Expr::Tag::IntLit:
            os << "IntLit <span class=\"ast-val\">" << e.intLit.value << "</span>";
            break;
        case Expr::Tag::BoolLit:
            os << "BoolLit <span class=\"ast-val\">" << (e.boolLit.value ? "true" : "false")
               << "</span>";
            break;
        case Expr::Tag::Id:
            os << "Id <span class=\"ast-val\">" << escapeHtml(e.id.name) << "</span>";
            if (e.inferredType.kind != TypeKind::Error)
                os << " <span class=\"type-tag\">" << e.inferredType.toString() << "</span>";
            break;
        case Expr::Tag::Bin:
            os << "Bin <span class=\"ast-val\">" << binOpLabel(e.bin.op) << "</span>";
            os << "<ul class=\"ast-children\">";
            appendExprHtml(os, *e.bin.left);
            appendExprHtml(os, *e.bin.right);
            os << "</ul>";
            break;
        case Expr::Tag::Unary:
            os << "Unary <span class=\"ast-val\">" << (e.unary.op == UnaryOp::Neg ? "-" : "!")
               << "</span><ul class=\"ast-children\">";
            appendExprHtml(os, *e.unary.operand);
            os << "</ul>";
            break;
    }
    os << "</div></li>";
}

void appendProgramHtml(std::ostringstream& os, const Program& p) {
    os << "<ul class=\"ast-tree\"><li class=\"ast-node\"><div class=\"ast-label root\">Program</div>";
    os << "<ul class=\"ast-children\"><li class=\"ast-node\"><div class=\"ast-label\">Decls</div><ul>";
    for (const auto& d : p.declarations) {
        os << "<li class=\"ast-node\"><div class=\"ast-label decl\">" << d.type.toString();
        for (size_t i = 0; i < d.names.size(); ++i) {
            if (i) os << ", ";
            os << " <span class=\"ast-val\">" << escapeHtml(d.names[i]) << "</span>";
        }
        os << "</div></li>";
    }
    os << "</ul></li><li class=\"ast-node\"><div class=\"ast-label\">Stmts</div><ul>";
    for (const auto& st : p.statements) appendStmtHtml(os, *st);
    os << "</ul></li></ul></li></ul>";
}

std::string statusIcon(const std::string& status) {
    if (status == "success") return "&#10003;";
    if (status == "error") return "&#10007;";
    if (status == "warning") return "&#9888;";
    return "&#9679;";
}

std::string numberedSource(const std::string& source, const std::vector<SourceError>& errors) {
    std::set<int> badLines;
    for (const auto& e : errors)
        if (e.line > 0) badLines.insert(e.line);

    std::ostringstream os;
    std::istringstream in(source);
    std::string line;
    int num = 1;
    while (std::getline(in, line)) {
        bool err = badLines.count(num) > 0;
        os << "<div class=\"src-line" << (err ? " err-line" : "") << "\">";
        os << "<span class=\"ln\">" << num << "</span>";
        os << "<span class=\"lc\">" << escapeHtml(line) << "</span></div>\n";
        ++num;
    }
    return os.str();
}

void writeStyle(std::ostringstream& html) {
    html << "<style>\n";
    html << "*{box-sizing:border-box;margin:0;padding:0}\n";
    html << "body{font-family:'Segoe UI',system-ui,sans-serif;background:#070b12;color:#e8eef7;min-height:100vh}\n";
    html << ".wrap{max-width:1400px;margin:0 auto;padding:24px}\n";
    html << ".hero{background:linear-gradient(135deg,#0d1b2e 0%,#162447 50%,#1a0a2e 100%);border:1px solid #2a3f6b;border-radius:16px;padding:28px 32px;margin-bottom:24px;position:relative;overflow:hidden}\n";
    html << ".hero::after{content:'';position:absolute;top:-50%;right:-20%;width:400px;height:400px;background:radial-gradient(circle,rgba(88,166,255,.15),transparent 70%);pointer-events:none}\n";
    html << ".hero h1{font-size:1.75rem;font-weight:700;background:linear-gradient(90deg,#58a6ff,#a371f7);-webkit-background-clip:text;-webkit-text-fill-color:transparent;margin-bottom:6px}\n";
    html << ".hero p{color:#8b9cb8;font-size:.9rem}\n";
    html << ".badges{display:flex;flex-wrap:wrap;gap:8px;margin-top:14px}\n";
    html << ".badge{padding:4px 12px;border-radius:20px;font-size:.72rem;font-weight:600;text-transform:uppercase;letter-spacing:.05em;border:1px solid}\n";
    html << ".badge.ok{background:rgba(63,185,80,.15);border-color:#3fb950;color:#3fb950}\n";
    html << ".badge.fail{background:rgba(248,81,73,.15);border-color:#f85149;color:#f85149}\n";
    html << ".badge.tech{background:rgba(88,166,255,.12);border-color:#58a6ff;color:#58a6ff}\n";
    html << ".stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px;margin-bottom:24px}\n";
    html << ".stat{background:#0f1623;border:1px solid #243049;border-radius:12px;padding:16px;text-align:center}\n";
    html << ".stat .num{font-size:1.6rem;font-weight:700;color:#58a6ff}\n";
    html << ".stat .lbl{font-size:.72rem;color:#6e7d96;text-transform:uppercase;margin-top:4px}\n";
    html << ".pipeline{display:flex;flex-wrap:wrap;gap:0;margin-bottom:24px;align-items:stretch}\n";
    html << ".phase{flex:1;min-width:160px;background:#0f1623;border:1px solid #243049;padding:16px;position:relative}\n";
    html << ".phase:first-child{border-radius:12px 0 0 12px}.phase:last-child{border-radius:0 12px 12px 0}\n";
    html << ".phase .icon{font-size:1.4rem;margin-bottom:6px}\n";
    html << ".phase.success .icon{color:#3fb950}.phase.error .icon{color:#f85149}\n";
    html << ".phase h3{font-size:.85rem;margin-bottom:2px}.phase .sub{font-size:.7rem;color:#6e7d96;margin-bottom:8px}\n";
    html << ".phase .ms{font-size:.68rem;color:#58a6ff;font-family:monospace}\n";
    html << ".phase .det{font-size:.72rem;color:#8b9cb8;margin-top:6px}\n";
    html << ".tabs{display:flex;gap:4px;margin-bottom:0;flex-wrap:wrap}\n";
    html << ".tab{padding:10px 18px;background:#0f1623;border:1px solid #243049;border-bottom:none;border-radius:8px 8px 0 0;cursor:pointer;font-size:.82rem;color:#8b9cb8;transition:.2s}\n";
    html << ".tab:hover,.tab.active{background:#162033;color:#58a6ff;border-color:#3d5a8a}\n";
    html << ".panel{display:none;background:#0f1623;border:1px solid #243049;border-radius:0 12px 12px 12px;padding:20px;margin-bottom:24px;min-height:200px}\n";
    html << ".panel.active{display:block}\n";
    html << ".src-wrap{font-family:Consolas,monospace;font-size:13px;background:#0a0e14;border-radius:8px;overflow:auto;max-height:400px}\n";
    html << ".src-line{display:flex;padding:2px 0}.src-line.err-line{background:rgba(248,81,73,.12)}\n";
    html << ".ln{color:#484f58;min-width:40px;text-align:right;padding:0 12px;user-select:none;border-right:1px solid #21262d}\n";
    html << ".lc{padding:0 12px;flex:1;white-space:pre}\n";
    html << "table{width:100%;border-collapse:collapse;font-size:13px}\n";
    html << "th,td{border:1px solid #243049;padding:10px 12px;text-align:left}\n";
    html << "th{background:#162033;color:#58a6ff;font-size:.75rem;text-transform:uppercase}\n";
    html << "tr:nth-child(even){background:#0a0e14}\n";
    html << ".tok-kind{color:#f778ba;font-weight:600;font-family:monospace}\n";
    html << ".tok-lex{color:#3fb950;font-family:monospace}\n";
    html << ".ast-tree{list-style:none;padding-left:0}\n";
    html << ".ast-children{margin-left:20px;padding-left:12px;border-left:2px solid #243049}\n";
    html << ".ast-label{display:inline-block;padding:5px 12px;border-radius:6px;background:#162033;border:1px solid #2a3f5f;font-size:.82rem;margin:3px 0}\n";
    html << ".ast-label.root{border-color:#58a6ff;background:rgba(88,166,255,.1)}\n";
    html << ".ast-label.stmt{border-color:#3fb950}.ast-label.expr{border-color:#d29922}\n";
    html << ".ast-label.decl{border-color:#f778ba}\n";
    html << ".ast-val{color:#79c0ff;font-weight:600}.type-tag{color:#6e7d96;font-size:.75rem}\n";
    html << "pre.ir{font-family:Consolas,monospace;font-size:13px;line-height:1.6;color:#79c0ff;background:#0a0e14;padding:16px;border-radius:8px;overflow:auto}\n";
    html << ".err-card{background:rgba(248,81,73,.08);border:1px solid #f85149;border-radius:8px;padding:12px 16px;margin:8px 0}\n";
    html << ".log{font-family:monospace;font-size:12px;color:#8b9cb8;line-height:1.8}\n";
    html << ".log .ok{color:#3fb950}.log .err{color:#f85149}\n";
    html << ".footer{text-align:center;color:#484f58;font-size:.75rem;margin-top:32px;padding:16px}\n";
    html << ".chips{display:flex;flex-wrap:wrap;gap:6px;margin:16px 0;padding:12px;background:#0a0e14;border-radius:8px;border:1px solid #243049}\n";
    html << ".chip{padding:4px 10px;border-radius:6px;background:#21262d;border:1px solid #30363d;font-size:12px}\n";
    html << ".chip-kind{color:#f778ba;font-weight:600;margin-right:4px}\n";
    html << ".chip-lex{color:#3fb950;font-family:monospace}\n";
    html << ".mermaid-wrap{background:#0a0e14;border-radius:8px;padding:16px;overflow:auto;border:1px solid #243049;margin-top:12px;min-height:120px}\n";
    html << ".mermaid-wrap .mermaid{display:flex;justify-content:center}\n";
    html << ".mermaid svg{max-width:100%}\n";
    html << ".grammar-pre{font-family:Consolas,monospace;font-size:12px;color:#8b9cb8;white-space:pre-wrap;margin:0}\n";
    html << ".derivation{font-family:monospace;font-size:12px;color:#6e7d96;line-height:1.9}\n";
    html << "</style>\n";
}

}  // namespace

bool writeHtmlReport(const std::string& outputPath, const CompileSnapshot& snap) {
    std::ostringstream html;
    html << "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">";
    html << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">";
    html << "<title>Mini Compiler Studio — " << escapeHtml(snap.sourcePath) << "</title>";
    writeStyle(html);
    html << "<script src=\"https://cdn.jsdelivr.net/npm/mermaid@10/dist/mermaid.min.js\"></script>";
    html << "</head><body><div class=\"wrap\">";

    html << "<div class=\"hero\"><h1>AST-Based Mini Compiler Studio</h1>";
    html << "<p>Lexical Analysis &rarr; LL(1) Parsing &rarr; AST Construction &rarr; Type Checking &rarr; IR Generation</p>";
    html << "<div class=\"badges\">";
    html << "<span class=\"badge tech\">C++17</span>";
    html << "<span class=\"badge tech\">Symbol Table</span>";
    html << "<span class=\"badge tech\">Three-Address Code</span>";
    html << "<span class=\"badge " << (snap.success ? "ok" : "fail") << "\">";
    html << (snap.success ? "Compilation Successful" : "Compilation Failed") << "</span>";
    html << "</div></div>";

    html << "<div class=\"stats\">";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.tokenCount << "</div><div class=\"lbl\">Tokens</div></div>";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.declCount << "</div><div class=\"lbl\">Declarations</div></div>";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.stmtCount << "</div><div class=\"lbl\">Statements</div></div>";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.irCount << "</div><div class=\"lbl\">IR Instructions</div></div>";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.phases.size() << "</div><div class=\"lbl\">Pipeline Phases</div></div>";
    html << "<div class=\"stat\"><div class=\"num\">" << snap.errors.size() << "</div><div class=\"lbl\">Diagnostics</div></div>";
    html << "</div>";

    html << "<h2 style=\"font-size:1rem;color:#8b9cb8;margin-bottom:12px\">Compilation Pipeline</h2>";
    html << "<div class=\"pipeline\">";
    for (const auto& ph : snap.phases) {
        html << "<div class=\"phase " << ph.status << "\">";
        html << "<div class=\"icon\">" << statusIcon(ph.status) << "</div>";
        html << "<h3>" << escapeHtml(ph.title) << "</h3>";
        html << "<div class=\"sub\">" << escapeHtml(ph.subtitle) << "</div>";
        html << "<div class=\"ms\">" << std::fixed << std::setprecision(2) << ph.durationMs << " ms</div>";
        html << "<div class=\"det\">" << escapeHtml(ph.detail) << "</div></div>";
    }
    html << "</div>";

    if (!snap.tokenChipsHtml.empty()) {
        html << "<h2 style=\"font-size:1rem;color:#8b9cb8;margin-bottom:8px\">Token Stream Preview</h2>";
        html << snap.tokenChipsHtml;
    }
    html << "<div class=\"tabs\">";
    html << "<div class=\"tab active\" data-tab=\"source\">Source</div>";
    html << "<div class=\"tab\" data-tab=\"tokens\">Tokens</div>";
    html << "<div class=\"tab\" data-tab=\"graphs\">Graphs</div>";
    html << "<div class=\"tab\" data-tab=\"ast\">AST</div>";
    html << "<div class=\"tab\" data-tab=\"symbols\">Symbols</div>";
    html << "<div class=\"tab\" data-tab=\"grammar\">FIRST/FOLLOW</div>";
    html << "<div class=\"tab\" data-tab=\"ir\">IR</div>";
    html << "<div class=\"tab\" data-tab=\"errors\">Errors</div>";
    html << "<div class=\"tab\" data-tab=\"log\">Log</div>";
    html << "</div>";

    html << "<div id=\"source\" class=\"panel active\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Source Program</h3>";
    html << "<p style=\"font-size:.8rem;color:#6e7d96;margin-bottom:12px\">File: <code>" << escapeHtml(snap.sourcePath)
         << "</code></p>";
    html << "<div class=\"src-wrap\">" << numberedSource(snap.sourceText, snap.errors) << "</div></div>";

    html << "<div id=\"tokens\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Lexical Token Stream</h3>";
    html << "<table><tr><th>#</th><th>Token Kind</th><th>Lexeme</th><th>Line</th><th>Col</th><th>Value</th></tr>";
    int n = 0;
    for (const auto& t : snap.tokens) {
        if (t.kind == TokenKind::EndOfFile || t.kind == TokenKind::Invalid) continue;
        html << "<tr><td>" << ++n << "</td>";
        html << "<td class=\"tok-kind\">" << escapeHtml(t.kindName()) << "</td>";
        html << "<td class=\"tok-lex\">" << escapeHtml(t.lexeme) << "</td>";
        html << "<td>" << t.line << "</td><td>" << t.column << "</td><td>";
        if (t.kind == TokenKind::IntLiteral) html << t.intValue;
        else html << "&mdash;";
        html << "</td></tr>";
    }
    html << "</table></div>";


    html << "<div id=\"graphs\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Visual Diagrams (Mermaid)</h3>";
    if (!snap.mermaidAst.empty()) {
        html << "<h4 style=\"color:#8b9cb8;margin:12px 0 8px\">AST Flowchart</h4>";
        html << "<div class=\"mermaid-wrap\"><div class=\"mermaid\" id=\"mermaid-ast\">" << snap.mermaidAst << "</div></div>";
    }
    if (!snap.mermaidCfg.empty()) {
        html << "<h4 style=\"color:#8b9cb8;margin:16px 0 8px\">Control Flow Graph (from IR)</h4>";
        html << "<div class=\"mermaid-wrap\"><div class=\"mermaid\" id=\"mermaid-cfg\">" << snap.mermaidCfg << "</div></div>";
    }
    if (snap.mermaidAst.empty() && snap.mermaidCfg.empty())
        html << "<p style=\"color:#6e7d96\">Diagrams available after successful parse.</p>";
    html << "</div>";

    html << "<div id=\"symbols\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Symbol Table</h3>";
    if (snap.symbols.empty()) {
        html << "<p style=\"color:#6e7d96\">No symbols (semantic analysis did not complete).</p>";
    } else {
        html << "<table><tr><th>Name</th><th>Type</th><th>Scope</th><th>Line</th></tr>";
        for (const auto& sym : snap.symbols) {
            html << "<tr><td class=\"tok-lex\">" << escapeHtml(sym.name) << "</td><td>"
                 << sym.type.toString() << "</td><td>" << sym.scopeLevel << "</td><td>" << sym.line
                 << "</td></tr>";
        }
        html << "</table>";
    }
    html << "</div>";

    html << "<div id=\"grammar\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">FIRST &amp; FOLLOW Sets (LL(1))</h3>";
    if (!snap.firstFollowHtml.empty()) html << snap.firstFollowHtml;
    else html << "<p style=\"color:#6e7d96\">Grammar tables appear on successful compile.</p>";
    html << "</div>";


    html << "<div id=\"ast\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Abstract Syntax Tree</h3>";
    if (snap.program) {
        appendProgramHtml(html, *snap.program);
    } else {
        html << "<p style=\"color:#f85149\">AST not built — fix syntax errors first.</p>";
    }
    html << "</div>";

    html << "<div id=\"ir\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Three-Address Intermediate Code</h3>";
    if (!snap.ir.empty()) {
        html << "<pre class=\"ir\">";
        for (const auto& instr : snap.ir) html << escapeHtml(instr.toString()) << "\n";
        html << "</pre>";
    } else {
        html << "<p style=\"color:#6e7d96\">IR not generated.</p>";
    }
    html << "</div>";

    html << "<div id=\"errors\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#f85149\">Error Diagnostics</h3>";
    if (snap.errors.empty()) {
        html << "<p style=\"color:#3fb950\">No errors detected.</p>";
    } else {
        for (const auto& e : snap.errors) {
            html << "<div class=\"err-card\">";
            if (e.line > 0) html << "<strong>Line " << e.line << ":</strong> ";
            html << escapeHtml(e.message) << "</div>";
        }
    }
    html << "</div>";

    html << "<" << "div" << " id=\"log\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Processing Log</h3>";
    html << "<div class=\"derivation\">";
    for (const auto& line : snap.parseLog) html << escapeHtml(line) << "<br>";
    html << "</div><div class=\"log\" style=\"margin-top:16px\">";
    for (const auto& ph : snap.phases) {
        html << "<div><span class=\"" << (ph.status == "success" ? "ok" : "err") << "\">[" << ph.status << "]</span> ";
        html << escapeHtml(ph.title) << " — " << ph.durationMs << " ms — " << escapeHtml(ph.detail) << "</div>";
    }
    html << "</div></div>";

    html << "<div class=\"footer\">Mini Compiler — Compiler Construction Project | Lexer &bull; Parser &bull; AST &bull; Semantic Analysis &bull; IR</div>";
    html << "</div>";

    html << "<script>";
    html << "mermaid.initialize({startOnLoad:false,theme:'dark',securityLevel:'loose'});";
    html << "async function renderMermaid(){if(typeof mermaid==='undefined')return;";
    html << "try{await mermaid.run({nodes:document.querySelectorAll('#graphs .mermaid')});}catch(e){console.error(e);}}";
    html << "document.querySelectorAll('.tab').forEach(t=>{t.addEventListener('click',async()=>{";
    html << "document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));";
    html << "document.querySelectorAll('.panel').forEach(x=>x.classList.remove('active'));";
    html << "t.classList.add('active');document.getElementById(t.dataset.tab).classList.add('active');";
    html << "if(t.dataset.tab==='graphs')setTimeout(renderMermaid,50);});});";
    html << "</script>";

    

    html << "</body></html>";

    std::ofstream file(outputPath);
    if (!file) return false;
    file << html.str();
    return static_cast<bool>(file);
}

}  // namespace mini
