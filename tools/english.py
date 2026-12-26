"""Generate the English sketch, demo and browser tests from the German sources."""
import json, re, shutil, subprocess, sys
from pathlib import Path
root = Path(__file__).resolve().parents[1]
src = root / 'skylight'
dest = root / '.work/en'
words = json.loads((root / 'tools/english.json').read_text(encoding='utf8'))
def tr(s):
    return words.get(s, s)
def sub(expr, text):
    return re.sub(expr, lambda m: m[1]+tr(m[2])+m[3], text)

for folder in ['Skylight','app','tests']:
    shutil.copytree(src/folder, dest/folder, dirs_exist_ok=True, ignore=shutil.ignore_patterns('__pycache__'))
for file in ['font.py','test.sh']:
    shutil.copy(src/file, dest/file)
for path in ('app/index.html','app/manifest.webmanifest','app/app.js','app/status.js','app/demo.js',
             'Skylight/bridge.h','font.py','app/build.py','app/test_app.py'):
    f = dest/path
    s = f.read_text(encoding='utf8')
    if path.endswith('html'):
        s = sub(r'(>)([^<>]+)(<)',s)
        s = sub(r'(aria-label=")([^"]*)(")',s)
    elif path.endswith('bridge.h'):
        s = sub(r'(")([^"\n]*)(")',s)
    elif path=='font.py':
        s = sub(r"(\(')([^'\n]*)(')",s)
    elif path.endswith(('.js','test_app.py')):
        s = s.replace("s.last+' s'", "s.last+' s ago'").replace("Math.floor(s.last/60)+' min'", "Math.floor(s.last/60)+' min ago'")
        s = sub(r"(')([^'\n]*)(')",s)
    s = s.replace('de-CH','en-GB').replace('Skylight · Vorschau','Skylight · Preview')
    f.write_text(s,encoding='utf8')
for file in ['font.py','app/build.py']:
    subprocess.run([sys.executable,file],cwd=dest,check=True)
shutil.copy(dest/'Skylight-Demo.html',root/'downloads/Demo-EN.html')
