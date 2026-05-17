from pathlib import Path

p = Path(r"d:\compiler\src\html_report.cpp")
t = p.read_text(encoding="utf-8")
t = t.replace(
    '<< snap.mermaidAst << "</motion></motion>"',
    '<< snap.mermaidAst << "</motion></motion>"',
)
t = t.replace('<< snap.mermaidAst << "</motion></motion>"', '<< snap.mermaidAst << "</div></motion>"')
# fix properly
t = t.replace('<< snap.mermaidAst << "</motion></motion>"', '<< snap.mermaidAst << "</div></div>"')
t = t.replace('<< snap.mermaidCfg << "</pre></div>"', '<< snap.mermaidCfg << "</motion></motion>"')
t = t.replace('<< snap.mermaidCfg << "</motion></motion>"', '<< snap.mermaidCfg << "</div></div>"')

old_script = """    html << "<script>mermaid.initialize({startOnLoad:true,theme:'dark',securityLevel:'loose'});</script>";
    html << "<script>";
    html << "document.querySelectorAll('.tab').forEach(t=>{t.addEventListener('click',()=>{";
    html << "document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));";
    html << "document.querySelectorAll('.panel').forEach(x=>x.classList.remove('active'));";
    html << "t.classList.add('active');document.getElementById(t.dataset.tab).classList.add('active');});});";"""

new_script = r'''    html << "<script>";
    html << "async function renderMermaid(){if(typeof mermaid==='undefined')return;";
    html << "try{await mermaid.run({nodes:document.querySelectorAll('#graphs .mermaid')});}catch(e){console.error(e);}}";
    html << "document.querySelectorAll('.tab').forEach(t=>{t.addEventListener('click',async()=>{";
    html << "document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));";
    html << "document.querySelectorAll('.panel').forEach(x=>x.classList.remove('active'));";
    html << "t.classList.add('active');document.getElementById(t.dataset.tab).classList.add('active');";
    html << "if(t.dataset.tab==='graphs')await renderMermaid();});});";
    html << "mermaid.initialize({startOnLoad:false,theme:'dark',securityLevel:'loose'});";
    html << "document.addEventListener('DOMContentLoaded',()=>{setTimeout(renderMermaid,300);});";
    html << "</script><script>";'''

if old_script in t:
    t = t.replace(old_script, new_script)
else:
    print("script block not found, patching init only")
    t = t.replace(
        'mermaid.initialize({startOnLoad:true',
        'mermaid.initialize({startOnLoad:false',
    )

# read current broken lines
if '</motion></motion>' in t:
    t = t.replace('</motion></motion>', '</motion></motion>')
    t = t.replace('</motion></motion>', '</div></motion>')
t = t.replace('</motion></motion>', '</div></div>')
t = t.replace('</pre></motion>', '</div></motion>')
t = t.replace('</pre></div>', '</div></div>', 1)  # only cfg if needed

# manual fix known broken
t = t.replace(
    'html << "<motion class=\\"mermaid-wrap\\"><motion class=\\"mermaid\\">" << snap.mermaidAst << "</motion></motion>";',
    'html << "<div class=\\"mermaid-wrap\\"><div class=\\"mermaid\\" id=\\"mermaid-ast\\">" << snap.mermaidAst << "</div></motion>";',
)
t = t.replace('motion', 'XXXDIVXXX')
t = t.replace('XXXDIVXXX', 'motion')  # noop test

# direct line fixes
lines = t.splitlines()
for i, line in enumerate(lines):
    if 'snap.mermaidAst' in line and 'mermaid-wrap' in line:
        lines[i] = '        html << "<div class=\\"mermaid-wrap\\"><motion class=\\"mermaid\\" id=\\"mermaid-ast\\">" << snap.mermaidAst << "</motion></motion>";'
        lines[i] = lines[i].replace('motion', 'div')
    if 'snap.mermaidCfg' in line and 'mermaid-wrap' in line:
        lines[i] = '        html << "<motion class=\\"mermaid-wrap\\"><motion class=\\"mermaid\\" id=\\"mermaid-cfg\\">" << snap.mermaidCfg << "</motion></motion>";'
        lines[i] = lines[i].replace('motion', 'div')
t = '\n'.join(lines) + '\n'

p.write_text(t, encoding='utf-8')
print('fixed')
