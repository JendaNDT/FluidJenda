"""Audit the offline player and the data for all 21 cases."""
from playwright.sync_api import sync_playwright
from series import archive, build, cases, check
import shutil

data, _ = check(archive)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=360, height=800), has_touch=True, offline=True)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((build/'Napln.html').read_text(encoding='utf-8'), timeout=60000)
    rows = p.evaluate("""()=>Object.fromEntries(Object.entries(data).map(([k,r])=>{
        if(r.values.length!==r.frames.length||r.frames.some(f=>!f.length||atob(f).length%5))
            throw Error(k);
        return [k,r.values]
    }))""")
    assert set(rows) == set(data)
    for tag, values in rows.items():
        assert values == [{k: round(v, 6) for k, v in row.items()} for row in data[tag][::2]], tag
    p.tap('#play')
    p.wait_for_function('frame>2 && playing')
    p.tap('#speed')
    assert p.evaluate('playing && rate===.5')
    p.tap('#play')
    assert p.evaluate('!playing')
    visited = set()
    for mode in ('draft', 'pour', 'flood'):
        p.tap(f'[data-mode="{mode}"]')
        p.tap('#end')
        for key in p.evaluate("menus[mode].keys"):
            p.select_option('#variant', key)
            assert p.evaluate("""k=>frame===60 && current===data[k] &&
              el('amount').textContent===ml(current.values[60].inside_ml)""", key)
            visited.add(key)
        for key in p.evaluate("menus[mode].short"):
            p.tap(f'[data-key="{key}"]')
            assert p.evaluate("k=>frame===60 && el('variant').value===k", key)
        p.tap('#chart', position=dict(x=37, y=12))
        assert p.evaluate("frame<4")
    assert visited == set(cases)
    p.select_option('#variant', 'flood10')
    p.evaluate('show(30)')
    assert p.evaluate("el('support').textContent.length>0")
    for w in (320, 360, 390, 1280):
        p.set_viewport_size(dict(width=w, height=800))
        for mode in ('draft', 'pour', 'flood'):
            p.tap(f'[data-mode="{mode}"]')
            assert p.evaluate('document.documentElement.scrollWidth<=innerWidth && frame===0'), (mode, w)
    browser.close()
    assert not errors, errors
    print(len(rows), 'offline captures,', sum(map(len, rows.values())), 'frames matched. Controls OK.')
