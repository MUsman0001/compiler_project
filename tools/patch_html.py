from pathlib import Path

p = Path(r"d:\compiler\src\html_report.cpp")
t = p.read_text(encoding="utf-8")

old_tabs = """    html << "<motion class=\\"tabs\\">";
    html << "<motion class=\\"tab active\\" data-tab=\\"source\\">Source Input</div>";
    html << "<motion class=\\"tab\\" data-tab=\\"tokens\\">Token Stream</div>";
    html << "<motion class=\\"tab\\" data-tab=\\"ast\\">AST Tree</div>";
    html << "<motion class=\\"tab\\" data-tab=\\"ir\\">IR / TAC</motion>";
    html << "<motion class=\\"tab\\" data-tab=\\"errors\\">Errors</div>";
    html << "<motion class=\\"tab\\" data-tab=\\"log\\">Processing Log</div>";
    html << "</div>";"""

# fix - use div from file
old_tabs = """    html << "<div class=\\"tabs\\">";
    html << "<div class=\\"tab active\\" data-tab=\\"source\\">Source Input</div>";
    html << "<motion class=\\"tab\\" data-tab=\\"tokens\\">Token Stream</div>";
    html << "<div class=\\"tab\\" data-tab=\\"ast\\">AST Tree</div>";
    html << "<div class=\\"tab\\" data-tab=\\"ir\\">IR / TAC</div>";
    html << "<div class=\\"tab\\" data-tab=\\"errors\\">Errors</div>";
    html << "<div class=\\"tab\\" data-tab=\\"log\\">Processing Log</div>";
    html << "</div>";"""

# Read actual
idx = t.find('html << "<motion class=\\"tabs\\">"')
if idx < 0:
    idx = t.find('html << "<div class=\\"tabs\\">"')
print("tabs at", idx)
start = t.find('    html << "<div class=\\"tabs\\">"')
end = t.find('    html << "<div id=\\"source\\"', start)
print(repr(t[start:end][:200]))

new_block = r'''    html << "<h2 style=\"font-size:1rem;color:#8b9cb8;margin:16px 0 12px\">Phase Timing (ms)</h2>";
    html << "<div class=\"chart-box\"><canvas id=\"phaseChart\"></canvas></motion>";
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
    html << "<motion class=\"tab\" data-tab=\"errors\">Errors</div>";
    html << "<div class=\"tab\" data-tab=\"log\">Log</div>";
    html << "</div>";

'''

new_block = new_block.replace("motion", "div")

if start >= 0 and end > start:
    t = t[:start] + new_block + t[end:]

# Insert graphs panel before ast panel
graphs_panel = r'''
    html << "<div id=\"graphs\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Visual Diagrams (Mermaid)</h3>";
    if (!snap.mermaidAst.empty()) {
        html << "<h4 style=\"color:#8b9cb8;margin:12px 0 8px\">AST Flowchart</h4>";
        html << "<div class=\"mermaid-wrap\"><pre class=\"mermaid\">" << snap.mermaidAst << "</pre></div>";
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
            html << "<tr><td class=\"tok-lex\">" << escapeHtml(sym.name) << "</td>";
            html << "<td>" << sym.type.toString() << "</td><td>" << sym.scopeLevel << "</td><td>"
                 << sym.line << "</td></tr>";
        }
        html << "</table>";
    }
    html << "</div>";

    html << "<div id=\"grammar\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">FIRST &amp; FOLLOW Sets (LL(1))</h3>";
    if (!snap.firstFollowHtml.empty()) html << snap.firstFollowHtml;
  else html << "<p style=\"color:#6e7d96\">Grammar tables generated on successful compile.</p>";
    html << "</div>";

'''

marker = '    html << "<div id=\\"ast\\" class=\\"panel\\">"'
if marker in t and 'id=\\"graphs\\"' not in t:
    t = t.replace(marker, graphs_panel + "\n" + marker, 1)

# Enhance log panel with parseLog
old_log = """    html << "<div id=\\"log\\" class=\\"panel\\"><h3 style=\\"margin-bottom:12px;color:#58a6ff\\">Processing Log</h3><div class=\\"log\\">";
    for (const auto& ph : snap.phases) {
        html << "<div>";
        html << "<span class=\\"" << (ph.status == "success" ? "ok" : "err") << "\\">[" << ph.status << "]</span> ";
        html << escapeHtml(ph.title) << " — " << ph.durationMs << " ms — " << escapeHtml(ph.detail);
        html << "</div>";
    }
    html << "</div></motion>";"""

new_log = r'''    html << "<motion id=\"log\" class=\"panel\"><h3 style=\"margin-bottom:12px;color:#58a6ff\">Processing Log</h3>";
    html << "<div class=\"derivation\">";
    for (const auto& line : snap.parseLog) html << escapeHtml(line) << "<br>";
    html << "</div><div class=\"log\" style=\"margin-top:16px\">";
    for (const auto& ph : snap.phases) {
        html << "<div><span class=\"" << (ph.status == "success" ? "ok" : "err") << "\">[" << ph.status << "]</span> ";
        html << escapeHtml(ph.title) << " — " << ph.durationMs << " ms — " << escapeHtml(ph.detail) << "</div>";
    }
    html << "</div></div>";'''.replace("motion", "div")

if old_log.replace("motion","motion") not in t:
    # find and replace simpler
    a = t.find('html << "<div id=\\"log\\"')
    b = t.find('html << "<div class=\\"footer\\"', a)
    if a > 0 and b > a:
        t = t[:a] + new_log + "\n\n    " + t[b:]

# Replace script
old_script = 'html << R"JS(<script>'
if old_script in t:
    script = r'''
    html << "<script>mermaid.initialize({startOnLoad:true,theme:'dark',securityLevel:'loose'});</script>";
    html << "<script>";
    html << "document.querySelectorAll('.tab').forEach(t=>{t.addEventListener('click',()=>{";
    html << "document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));";
    html << "document.querySelectorAll('.panel').forEach(x=>x.classList.remove('active'));";
    html << "t.classList.add('active');document.getElementById(t.dataset.tab).classList.add('active');});});";
    html << "const labels=[];const data=[];const colors=[];";
    for (const auto& ph : snap.phases) {
        if (ph.id == "done") continue;
        html << "labels.push('" << escapeHtml(ph.title) << "');data.push(" << ph.durationMs << ");";
        html << "colors.push('" << (ph.status == "success" ? "#3fb950" : "#f85149") << "');";
    }
    html << "new Chart(document.getElementById('phaseChart'),{type:'bar',data:{labels,datasets:[{label:'ms',data,backgroundColor:colors}]},options:{plugins:{legend:{display:false}},scales:{y:{beginAtZero:true,ticks:{color:'#8b9cb8'}},x:{ticks:{color:'#8b9cb8'}}}}});";
    html << "</script>";
'''
    si = t.find('html << R"JS(<script>')
    ei = t.find('</script>)JS";', si) + len('</script>)JS";')
    if si > 0:
        t = t[:si] + script.strip() + "\n\n    " + t[ei:]

p.write_text(t, encoding="utf-8")
print("patched ok")
