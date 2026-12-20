"""Check static bilingual call sites and menu items without translating file data."""
from pathlib import Path
import ast
import re

literal = r'"(?:\\.|[^"\\])*"'
pair = re.compile(r'\bUI\(\s*((?:'+literal+r'\s*)+),\s*((?:'+literal+r'\s*)+)\)')
item = re.compile(r'\.text\s*=\s*('+literal+r'),\s*\.text_es\s*=\s*('+literal+r')')
arg = re.compile(r'%(?:%|[-+ #0]*[\d*]*(?:\.[\d*]+)?(?:hh|h|ll|l|z)?[discuXxfg])')
button = re.compile(r'^[ABCLRZS]: ')
files = [*Path("src/menu").rglob("*.c"), Path("src/flashcart/flashcart.c"), Path("src/menu/views/discovery.inc"), Path("src/menu/inspect_paks.h")]
pairs = set()
labels = 0

def decode(st):
    return "".join(ast.literal_eval(s) for s in re.findall(literal,st))

for f in files:
    code = f.read_text(encoding="utf-8")
    for guard in (pair,item):
        for match in guard.finditer(code):
            en,es = map(decode,match.groups())
            ctx = (f, en, es)
            assert arg.findall(en)==arg.findall(es), ctx
            if button.match(en):
                assert es[:3]==en[:3], ctx
                if "\n" not in en and "   " not in en:
                    assert len(es[3:].encode())<32, ctx
            if guard == item:
                assert bool(en)==bool(es) and len(es)<=54, ctx
                labels += 1
            pairs.add((en,es))
# The hub builds its entries dynamically using UI() instead of .text_es.
hub=Path("src/menu/views/settings_editor.c").read_text()
rows=len(re.findall(r"(?m)^\s*(?:OPT|GO|CMD|ADD)\(",hub))
assert labels>=30 and rows>=45 and len(pairs)>550
print(f"Shared panel: {rows} dynamic rows checked with UI() pairs.")
print(f"EN/ES: {len(pairs)} distinct literal pairs, {labels} bilingual static entries. Printf arguments and controller prefixes OK.")
