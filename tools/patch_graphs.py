from pathlib import Path

p = Path(r"d:\compiler\src\html_report.cpp")
t = p.read_text(encoding="utf-8")
marker = '    html << "<motion id=\\"ast\\" class=\\"panel\\"><h3'
marker = '    html << "<div id=\\"ast\\" class=\\"panel\\"><h3'
if 'id=\\"graphs\\"' in t:
    print("graphs already present")
else:
    block = r'''
    html << "<div id=\"graphs\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Visual Diagrams (Mermaid)</h3>";
    if (!snap.mermaidAst.empty()) {
        html << "<h4 style=\"color:#8b9cb8;margin:12px 0 8px\">AST Flowchart</h4>";
        html << "<motion class=\"mermaid-wrap\"><pre class=\"mermaid\">" << snap.mermaidAst << "</pre></div>";
    }
    if (!snap.mermaidCfg.empty()) {
        html << "<h4 style=\"color:#8b9cb8;margin:16px 0 8px\">Control Flow Graph (from IR)</h4>";
        html << "<div class=\"mermaid-wrap\"><pre class=\"mermaid\">" << snap.mermaidCfg << "</pre></div>";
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

'''
    block = block.replace("motion", "div")
    t = t.replace(marker, block + "\n" + marker, 1)
    p.write_text(t, encoding="utf-8")
    print("inserted graphs block")
