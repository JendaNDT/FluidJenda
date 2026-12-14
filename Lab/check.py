"""Optional smoke test after build.py. Requires playwright and Chromium."""
from pathlib import Path
from shutil import which
from playwright.sync_api import sync_playwright

html = Path(__file__).resolve().parents[1] / 'build/web/FluidJenda.html'
with sync_playwright() as driver:
    browser = driver.chromium.launch(executable_path=which('chromium'))
    page = browser.new_page()
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content(html.read_text(encoding='utf-8'))

    def advance(ticks):
        return page.evaluate('(n) => {for(let i=0;i<n;++i) run(1);update();return m}', ticks)

    page.wait_for_selector('body[data-ready="true"]')
    assert page.locator('#fail').is_hidden()
    page.click('#step')
    assert page.evaluate('m[0]') == 0.1
    page.click('#reset')
    for index, expected in enumerate([['Zavřeno 9,1 s', 'Otevřeno 50,1 s'],
                                      ['Zavřeno 8,7 s', 'Otevřeno 46,8 s']]):
        page.select_option('#res', index=index)
        page.evaluate("by('pulse').click();by('play').click()")
        advance(50)
        page.click('#save')
        closed = advance(150)
        assert closed[0] == 20 and closed[8] == 0 and closed[10] == 1
        state = advance(350)
        assert page.evaluate('events[0]') == expected
        assert abs(state[4]+state[5]-state[6]) < 1.e-7
        if index == 0:
            page.click('#restore')
            assert page.evaluate('m[0]') == 5 and page.evaluate('stopAt') == 20
            assert state == advance(500)
        page.click('#reset')
    page.select_option('#res', index=0)
    page.evaluate("by('break').click();by('play').click()")
    advance(15)
    page.click('#save')
    flooded = advance(280)
    assert flooded[10:14] == [1]*4 and page.inner_text('#recommend') == 'Počkat'
    page.click('#restore')
    assert flooded == advance(280)
    page.click('#mesh')
    page.select_option('#profile', index=1)
    for width in [350, 390, 820, 1024, 1440]:
        page.set_viewport_size(dict(width=width, height=800))
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
    print('OK: gate, breach, two resolutions, volume, restore, controls and layout')
