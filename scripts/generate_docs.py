#!/usr/bin/env python3
"""Generate lightweight standalone HTML and PDFs when WeasyPrint is available."""
from pathlib import Path
import html, subprocess, shutil
ROOT=Path(__file__).parents[1]; OUT=ROOT/'docs'/'pdf'; OUT.mkdir(parents=True,exist_ok=True)
def markdownish(path):
    text=path.read_text(encoding='utf-8')
    return '<pre style="white-space:pre-wrap;font-family:Vazirmatn,DejaVu Sans">'+html.escape(text)+'</pre>'
docs=[('Operating-Systems-Project-Report-FA.pdf','project_report.fa.md'),('Installation-and-Execution-Guide-FA.pdf','execution_guide.md'),('System-Architecture-and-Design.pdf','architecture.md'),('Project-Defense-Guide-FA.pdf','presentation_guide.fa.md'),('Operating-Systems-Viva-Questions-FA.pdf','viva_questions.fa.md'),('Testing-and-Verification-Report.pdf','testing.md')]
for target, source in docs:
    src=ROOT/'docs'/source
    if not src.exists(): continue
    html_path=ROOT/'/tmp' if False else OUT/(target+'.html')
    body=markdownish(src)
    html_path.write_text('<html><meta charset="utf-8"><style>@page{size:A4;margin:18mm}body{direction:rtl}pre{direction:rtl}</style>'+body+'</html>',encoding='utf-8')
    if shutil.which('weasyprint'):
        subprocess.run(['weasyprint',str(html_path),str(OUT/target)],check=True)
html_dir=ROOT/'docs'/'html'; html_dir.mkdir(exist_ok=True)
(html_dir/'index.html').write_text('<meta charset="utf-8"><h1>Concurrent Library Project</h1><ul>'+''.join(f'<li><a href="../{p}">{p}</a></li>' for p in ['../README.md','../README.fa.md','architecture.md','synchronization.md','testing.md'])+'</ul>',encoding='utf-8')
