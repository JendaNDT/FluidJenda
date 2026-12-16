"""Offline browser checks for the paired hold and release players."""
import shutil
from playwright.sync_api import sync_playwright
from Lab.Hold.series import arrival, gap, release
from Lab.Hold.web import instant, averaged


def check(page_file, data, extra):
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
        errors = []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.set_content(page_file.read_text(encoding='utf-8'), timeout=60000)
        assert not errors, errors
        assert page.evaluate('frame===300 && zoom && direction==="down" && radius===48')
        for d, r, s in data:
            rows = page.evaluate('k=>data[k].map(({section,...a})=>({...a,n:atob(section).length}))', f'{d}{r}{s}')
            assert len(rows) == 421
            source = data[d, r, s][arrival(d):]
            for i, row in enumerate(rows):
                assert row['n'] > 0 and row['n'] % 4 == 0
                for key in instant+extra:
                    gap.near(row[key], source[i][key])
                start = release+1 if i > release else 1
                recent = source[start:i+1][-12:] if i else source[:1]
                for key in averaged:
                    gap.near(row[key], sum(a[key] for a in recent)/len(recent))
                gap.near(row['bottom_N']-row['top_N'], row['water_N'], 2e-6)
        for d, r in dict.fromkeys((d,r) for d,r,s in data):
            page.locator('#direction button').nth(int(d=='up')).tap()
            page.locator('#radius button').nth(int(r==38)).tap()
            assert page.evaluate('[direction,radius]') == [d,r]
            for tab in range(4):
                page.locator('nav button').nth(tab).tap()
                page.locator('#jump').tap()
                assert page.evaluate('[frame,tab]') == [300,tab]
                if not page.evaluate('zoom'):
                    page.locator('#zoom').tap()
                assert page.evaluate('zoom && frame===300')
                page.screenshot(path=page_file.parent/f'look-{d}-{r}-{tab}.png', full_page=True)
                for width in (320, 360, 1280, 390):
                    page.set_viewport_size(dict(width=width, height=844))
                    assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (width, tab)
                page.locator('#chart').tap()
                assert page.evaluate('release<frame && frame<limit')
                page.locator('#end').tap()
                assert page.evaluate('frame===420')
                assert page.evaluate('!/(NaN|undefined|Infinity)/.test(document.body.innerText)')
                page.locator('#start').tap()
                assert page.evaluate('frame===0 && !zoom')
                page.locator('#scrub').press('End')
                assert page.evaluate('frame===420 && !document.body.innerText.includes("NaN")')
            assert page.evaluate('document.querySelector("#metrics").innerText.length > 0')
            page.locator('#play').tap()
            page.wait_for_function('frame>from')
            page.locator('#play').tap()
            assert page.evaluate('!playing')
            for start in range(0,421,50):
                page.evaluate('a=>{for(let i=a;i<=Math.min(limit,a+49);i++)draw(i)}',start)
        assert not errors, errors
        print('3368 slices and measurements checked offline, 4 views, 4 scenarios')
        browser.close()
