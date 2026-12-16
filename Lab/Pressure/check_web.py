"""Chromium offline smoke test for the standalone player."""
import shutil
from playwright.sync_api import sync_playwright
from series import build, cases, modes, read, runs

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=850), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Tlak.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    seen = set()
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        page.locator('#end').tap()
        page.screenshot(path=build/f'look{tab}.png', full_page=True)
        for key in page.locator('#case option').evaluate_all('(options)=>options.map(s=>s.value)'):
            page.select_option('#case', key)
            for mode in modes:
                page.select_option('#mode', mode)
                case = key.replace('half', mode)
                assert page.evaluate('current.values[frame]') == read(runs, case)[-1], case
                assert page.evaluate("el('scene').height>400")
                seen.add(case)
        page.select_option('#mode', 'half')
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
    assert set(cases) == seen and not errors, errors
    print(len(seen), 'cases offline OK')
    browser.close()
