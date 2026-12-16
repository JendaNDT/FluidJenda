"""Offline and touch checks for the mobile player, including the early stops."""
import shutil
from playwright.sync_api import sync_playwright
from series import build, audit, runs

data = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Odpuzovani.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    seen = set()
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        page.select_option('#case', 'short')
        page.locator('#end').tap()
        page.screenshot(path=build/f'look{tab}.png', full_page=True)
        for width in (320, 360, 1280, 390):
            page.set_viewport_size(dict(width=width, height=844))
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
        page.locator('#chart').tap()
        assert page.evaluate('0<frame && frame<limit')
        page.locator('#play').tap()
        page.wait_for_function('frame>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#scrub').press('Home')
        assert page.evaluate('frame===0')
        options = '(opts)=>opts.map(s=>s.value)'
        for mode in page.locator('#mode option').evaluate_all(options):
            page.select_option('#mode', mode)
            for key in page.locator('#case option').evaluate_all(options):
                page.select_option('#case', key)
                page.locator('#end').tap()
                index, rows = page.evaluate('[frame,keys.map(k=>[k,data[k].values[frame]])]')
                assert index == len(data[rows[1][0]])-1
                for name, row in rows:
                    assert row == data[name][index], name
                    seen.add(name)
                assert bool(page.inner_text('#alert')) == (index < 144)
    assert set(data) == seen and not errors, errors
    print(len(seen), 'cases offline OK')
    browser.close()
