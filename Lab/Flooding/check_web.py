"""Verify playback and the complete 30 Hz data on an offline touch device."""
import shutil
from playwright.sync_api import sync_playwright
from series import build, audit, runs

data = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Zaplaveni.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    assert page.evaluate('frame===243 && limit===600')
    for radius in (38, 48):
        rows = page.evaluate('r=>data[r].map(({image,...v})=>v)', radius)
        assert len(rows) == 601
        entered = left = 0
        for i, row in enumerate(rows):
            source = data[radius][2*i]
            for field in ('base_mm', 'time_s', 'inside_ml', 'from_bath_ml', 'far_mm', 'envelope_ml', 'outside_ml'):
                assert abs(source[field]-row[field]) < 1e-6
            assert row['entered'] >= entered and row['left'] >= left
            entered, left = row['entered'], row['left']
            assert round(row['delivered_ml'])+entered-left == row['inside_ml']
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        page.locator('#end').tap()
        assert page.evaluate('frame===600')
        page.screenshot(path=build/f'look{tab}.png', full_page=True)
        for width in (320, 360, 1280, 390):
            page.set_viewport_size(dict(width=width, height=844))
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
        page.locator('#jump').tap()
        assert page.evaluate('frame===243')
        page.locator('#chart').tap()
        assert page.evaluate('0<frame && frame<limit && frame!==243')
        page.locator('#play').tap()
        page.wait_for_function('frame>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#scrub').press('Home')
        assert page.evaluate('frame===0')
    for start in range(0,601,50):
        page.evaluate('start=>{for(let i=start;i<=Math.min(limit,start+49);i++)draw(i)}',start)
    assert not errors, errors
    print('1202 slices and 3 tabs offline OK')
    browser.close()
