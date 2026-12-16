"""Offline phone layout and playback checks on every pair of captures."""
import shutil
from playwright.sync_api import sync_playwright
from series import build, cycles, pushes, read, runs

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=850), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Cyklus.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    seen = set()
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        page.locator('#end').tap()
        page.screenshot(path=build/f'look{tab}.png', full_page=True)
        for key in page.locator('#case option').evaluate_all('(options)=>options.map(s=>s.value)'):
            if tab != 1:
                page.select_option('#case', key)
            for mode in page.locator('#mode option').evaluate_all('(options)=>options.map(s=>s.value)'):
                if page.is_visible('#settings'):
                    page.select_option('#mode', mode)
                for name, row in page.evaluate('keys.map(k=>[k,data[k].values[frame]])'):
                    assert row == read(runs, name)[-1], name
                    seen.add(name)
                assert page.evaluate("el('scene').height===900")
        for width in (320, 360, 1280, 390):
            page.set_viewport_size(dict(width=width, height=844))
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
        page.locator('#chart').tap()
        assert page.evaluate('0<frame && frame<current.values.length-1')
        page.locator('#play').tap()
        page.wait_for_function('frame>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#scrub').press('Home')
        assert page.evaluate('frame===0')
    assert set(cycles) | set(pushes) == seen, seen
    assert not errors, errors
    print(len(seen), 'cases offline OK')
    browser.close()
