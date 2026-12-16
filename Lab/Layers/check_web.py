"""Offline check of the actual slice data and touch controls."""
import shutil
from playwright.sync_api import sync_playwright
from series import audit, build, cases, runs, scans, stops

raw = audit(runs)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content((build/'Vrstvy.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    seen = set()
    for tab in range(3):
        page.locator('nav button').nth(tab).tap()
        if tab != 1:
            page.select_option('#spacing', '15')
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
        for d in (['15'] if tab == 1 else ['15', '10']):
            if tab != 1:
                page.select_option('#spacing', d)
            values = page.locator('#mode option').evaluate_all('(opts)=>opts.map(s=>s.value)')
            for mode in values if tab == 0 else ['']:
                if mode:
                    page.select_option('#mode', mode)
                names, groups = page.evaluate('''[keys, [topRows,bottomRows].map(
                    a=>a.map(({image,...v})=>v))]''')
                expected = [15, 73, 244][tab]
                assert all(len(group) == expected for group in groups)
                if tab == 0:
                    assert [r['base_mm'] for r in groups[0]] == [r['base_mm'] for r in groups[1]]
                for j, group in enumerate(groups):
                    name = names[j if tab else 0]
                    seen.add(name)
                    by_frame = ({r['frame']: r for r in stops(name, raw[name])}
                                if name in scans else dict(enumerate(raw[name])))
                    for v in group:
                        source = by_frame[v['frame']]
                        for key, x in v.items():
                            if key != 'frame':
                                assert abs(x-source[key]) < 1e-6, (name, key, v['frame'])
                page.evaluate('for(let i=0;i<=limit;i++)draw(i)')
    assert seen == set(cases) and not errors, errors
    print(len(seen), 'cases offline OK')
    browser.close()
