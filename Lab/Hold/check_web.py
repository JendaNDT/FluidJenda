"""Exercise both contact settings, the time cursor, graph and offline slice data."""
import shutil
from playwright.sync_api import sync_playwright
from series import arrival, audit, build, cases, gap, runs

data = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Vydrz.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    assert page.evaluate('frame===27 && release===300 && limit===420 && radius===48')
    for d, r in cases:
        rows = page.evaluate('k=>data[k].map(({section,...a})=>({...a,n:atob(section).length}))', d+str(r))
        assert len(rows) == 421
        source = data[d, r][arrival(d):]
        for i, row in enumerate(rows):
            assert row['n'] > 0 and row['n'] % 4 == 0
            gap.near(row['gap_mm'], source[i]['gap_mm'])
            recent = source[max(1, i-11):i+1] if i else source[:1]
            for key in ('water_N', 'layer_mm_s', 'contact_N'):
                gap.near(row[key], sum(a[key] for a in recent)/len(recent))
            gap.near(row['bottom_N']-row['top_N'], row['water_N'], 2e-6)
    for j, r in enumerate(gap.radii):
        page.locator('.switch button').nth(j).tap()
        assert page.evaluate('radius') == r
        for tab in range(3):
            page.locator('nav button').nth(tab).tap()
            page.locator('#jump').tap()
            assert page.evaluate('frame===300')
            page.screenshot(path=build/f'look-{r}-{tab}.png', full_page=True)
            for width in (320, 360, 1280, 390):
                page.set_viewport_size(dict(width=width, height=844))
                assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
            page.locator('#chart').tap()
            assert page.evaluate('early<frame && frame<release')
            page.locator('#end').tap()
            assert page.evaluate('frame===420')
            page.locator('#early').tap()
            assert page.evaluate('frame===27')
            page.locator('#play').tap()
            page.wait_for_function('frame>from')
            page.locator('#play').tap()
            assert page.evaluate('!playing')
            page.locator('#scrub').press('Home')
            assert page.evaluate('frame===0 && !document.body.innerText.includes("NaN")')
        for start in range(0,421,50):
            page.evaluate('a=>{for(let i=a;i<=Math.min(limit,a+49);i++)draw(i)}',start)
    assert not errors, errors
    print('1684 sections and all three views checked offline for both radii')
    browser.close()
