"""Offline and touch verification for both directions and both contact radii."""
import shutil
from playwright.sync_api import sync_playwright
from series import audit, build, cases, branches, near, runs
from web import ticks

data = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Dosah.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    assert page.evaluate('tick===1 && radius===48 && direction==="down"')
    assert page.evaluate('ticks') == ticks
    for d, r in cases:
        for b in branches:
            rows = page.evaluate('([k,b])=>data[k][b].map(({view,...a})=>({...a,n:view?atob(view).length:0}))',
                                 [d+str(r),b])
            assert len(rows) == 481
            for i, row in enumerate(rows):
                source = data[d,r][b][i]
                assert row.pop('n') == (source['below_ml']*7 if i in ticks else 0)
                for k,v in row.items():
                    near(v, source[k])
        page.locator('.switch').first.locator('button').nth(0 if r==48 else 1).tap()
        page.locator('#direction button').nth(0 if d=='down' else 1).tap()
        assert page.evaluate('[direction,radius]') == [d,r]
        for tab in range(3):
            page.locator('nav button').nth(tab).tap()
            page.locator('#jump').tap()
            assert page.evaluate('tick===1')
            page.locator('#chart').tap()
            assert page.evaluate('tick>8 && tick<480')
            page.screenshot(path=build/f'look-{d}-{r}-{tab}.png', full_page=True)
            for width in (320,360,1280,390):
                page.set_viewport_size(dict(width=width, height=844))
                assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width,tab)
            page.locator('#end').tap()
            assert page.evaluate('tick===480')
            page.locator('#initial').tap()
            assert page.evaluate("tick===0 && !document.body.innerText.includes('NaN')")
        page.locator('#play').tap()
        page.wait_for_function('tick>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#scrub').press('Home')
        assert page.evaluate('tick===0')
        for start in range(0,len(ticks),25):
            page.evaluate('i=>ticks.slice(i,i+25).forEach(t=>draw(t))',start)
    assert not errors, errors
    print('1016 particle views and 3840 measurements checked offline')
    browser.close()
