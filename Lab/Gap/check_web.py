"""Offline checks for touch screens and both complete particle records."""
import shutil
from playwright.sync_api import sync_playwright
from series import build, audit, runs
from web import pack

data = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Mezera.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    assert page.evaluate('frame===90 && previous===252 && limit===312')
    for radius in (38, 48):
        rows = page.evaluate('r=>data[r]', radius)
        assert len(rows) == 313 and rows == pack(radius, data[radius])
        for i in range(18, 253, 18):
            r = rows[i]
            assert abs(r['bottom_N']-r['top_N']-r['water_N']) < 2e-6
            assert abs(r['bottom_Pa']*.0225-r['bottom_N']) < 1e-6
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        page.locator('#end').tap()
        assert page.evaluate('frame===312')
        page.screenshot(path=build/f'look{tab}.png', full_page=True)
        for width in (320, 360, 1280, 390):
            page.set_viewport_size(dict(width=width, height=844))
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
        page.locator('#jump').tap()
        assert page.evaluate('frame===252')
        page.locator('#chart').tap()
        assert page.evaluate('0<frame && frame<limit && frame!==252')
        page.locator('#play').tap()
        page.wait_for_function('frame>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#scrub').press('Home')
        assert page.evaluate('frame===0 && !document.body.innerText.includes("NaN")')
    for start in range(0,313,50):
        page.evaluate('start=>{for(let i=start;i<=Math.min(limit,start+49);i++)draw(i)}',start)
    assert not errors, errors
    print('626 slices and 3 tabs offline OK')
    browser.close()
