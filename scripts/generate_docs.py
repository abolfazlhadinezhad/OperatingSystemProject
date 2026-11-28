#!/usr/bin/env python3
"""Generate lightweight standalone HTML and PDFs when WeasyPrint is available."""
from pathlib import Path
import html, re, subprocess, shutil, tempfile
ROOT=Path(__file__).parents[1]; OUT=ROOT/'docs'/'pdf'; OUT.mkdir(parents=True,exist_ok=True)
def inline(text):
    escaped=html.escape(text)
    return re.sub(r'`([^`]+)`',r'<code>\1</code>',re.sub(r'\*\*([^*]+)\*\*',r'<strong>\1</strong>',escaped))
def render_markdown(path):
    lines=path.read_text(encoding='utf-8').splitlines(); out=[]; i=0; list_tag=None
    def close_list():
        nonlocal list_tag
        if list_tag: out.append(f'</{list_tag}>'); list_tag=None
    while i<len(lines):
        line=lines[i]
        if line.startswith('```'):
            close_list(); code=[]; i+=1
            while i<len(lines) and not lines[i].startswith('```'): code.append(lines[i]); i+=1
            out.append('<pre><code>'+html.escape('\n'.join(code))+'</code></pre>')
        elif line.startswith('|'):
            close_list(); rows=[]
            while i<len(lines) and lines[i].startswith('|'):
                cells=[x.strip() for x in lines[i].strip('|').split('|')]
                if not all(re.fullmatch(r':?-{3,}:?',x) for x in cells): rows.append(cells)
                i+=1
            if rows:
                out.append('<table><thead><tr>'+''.join('<th>'+inline(x)+'</th>' for x in rows[0])+'</tr></thead><tbody>')
                for row in rows[1:]: out.append('<tr>'+''.join('<td>'+inline(x)+'</td>' for x in row)+'</tr>')
                out.append('</tbody></table>')
            continue
        elif line.startswith('#'):
            close_list(); level=min(6,len(line)-len(line.lstrip('#'))); out.append(f'<h{level}>{inline(line[level:].strip())}</h{level}>')
        elif re.match(r'^\s*[-*] ',line):
            if list_tag!='ul': close_list(); out.append('<ul>'); list_tag='ul'
            out.append('<li>'+inline(line.strip()[2:])+'</li>')
        elif re.match(r'^\s*\d+\. ',line):
            if list_tag!='ol': close_list(); out.append('<ol>'); list_tag='ol'
            out.append('<li>'+inline(re.sub(r'^\s*\d+\. ','',line))+'</li>')
        elif not line.strip(): close_list()
        else: close_list(); out.append('<p>'+inline(line)+'</p>')
        i+=1
    close_list()
    return '\n'.join(out)
docs=[('Operating-Systems-Project-Report-FA.pdf','project_report.fa.md'),('Installation-and-Execution-Guide-FA.pdf','execution_guide.fa.md'),('System-Architecture-and-Design.pdf','architecture.md'),('Project-Defense-Guide-FA.pdf','presentation_guide.fa.md'),('Operating-Systems-Viva-Questions-FA.pdf','viva_questions.fa.md'),('Testing-and-Verification-Report.pdf','testing.md')]
for target, source in docs:
    src=ROOT/'docs'/source
    if not src.exists(): continue
    body=render_markdown(src)
    is_fa='.fa.' in source
    direction='rtl' if is_fa else 'ltr'
    css='''@page{size:A4;margin:18mm;@bottom-right{content:counter(page);font:9pt sans-serif;color:#607080}}body{font-family:"Noto Sans","DejaVu Sans",sans-serif;direction:'''+direction+''';line-height:1.65;color:#17232d}h1,h2,h3{color:#176b5b;page-break-after:avoid}h1{font-size:22pt;border-bottom:2px solid #176b5b;padding-bottom:6pt}h2{font-size:16pt;margin-top:20pt}p,li{font-size:10.5pt}code{font-family:"DejaVu Sans Mono",monospace;background:#eef2f5;direction:ltr}pre{font:8pt "DejaVu Sans Mono",monospace;background:#eef2f5;padding:9pt;white-space:pre-wrap;direction:ltr}table{border-collapse:collapse;width:100%;font-size:9pt;margin:10pt 0}th,td{border:1px solid #aab7c1;padding:5pt;text-align:start}th{background:#e5f1ed}'''
    with tempfile.TemporaryDirectory(prefix='library-doc-') as temp_dir:
        html_path=Path(temp_dir)/'document.html'
        html_path.write_text('<!doctype html><html><meta charset="utf-8"><style>'+css+'</style><body>'+body+'</body></html>',encoding='utf-8')
        if shutil.which('weasyprint'):
            subprocess.run(['weasyprint',str(html_path),str(OUT/target)],check=True)
html_dir=ROOT/'docs'/'html'; html_dir.mkdir(exist_ok=True)
(html_dir/'index.html').write_text('<meta charset="utf-8"><h1>Concurrent Library Project</h1><ul>'+''.join(f'<li><a href="{p}">{p}</a></li>' for p in ['../../README.md','../../README.fa.md','../architecture.md','../synchronization.md','../testing.md'])+'</ul>',encoding='utf-8')
