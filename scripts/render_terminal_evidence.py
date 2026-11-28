#!/usr/bin/env python3
from pathlib import Path
import html
root=Path(__file__).parents[1]
src=root/'docs/evidence/manual-executions.txt'
out=root/'docs/screenshots/execution/manual-runs.svg'
out.parent.mkdir(parents=True,exist_ok=True)
lines=src.read_text(encoding='utf-8').splitlines()
width=1500
height=max(180,40+len(lines)*22)
body=''.join(f'<text x="24" y="{40+i*22}" fill="#d7e1ea">{html.escape(line)}</text>' for i,line in enumerate(lines))
out.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}"><rect width="100%" height="100%" fill="#101820"/><text x="24" y="22" fill="#79d99a" font-family="monospace" font-size="16">Actual WSL2 terminal output (rendered evidence)</text><g font-family="monospace" font-size="15">{body}</g></svg>',encoding='utf-8')
