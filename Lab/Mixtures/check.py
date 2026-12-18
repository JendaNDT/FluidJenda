"""Offline desktop playback and numeric spot checks in Chromium."""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright
from compare import CASES, read

root = Path(sys.argv[1]).resolve()
with sync_playwright() as pw:
    browser = pw.chromium.launch(headless=True, executable_path=sys.argv[2] if len(sys.argv)>2 else None,
                                 args=['--disable-gpu', '--disable-dev-shm-usage', '--disable-background-networking'])
    p = browser.new_page(viewport={'width': 1366, 'height': 920}, offline=True)
    p.set_default_timeout(10000)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((root/'Smesi.html').read_text(encoding='utf-8'), timeout=30000)
    assert not errors, errors
    p.screenshot(path=str(root/'viewer.png'), full_page=True)
    for i, key in enumerate(CASES):
        if i in (0, 5):
            p.locator('nav button').nth(i//5).click()
        p.select_option('#case', str(i))
        frames = read(root, key)
        for t in (0, 15, 600):
            p.locator('#seek').evaluate('(e,t)=>{e.value=t;e.dispatchEvent(new Event("input"))}', t)
            expected = f"{frames[t]['below_ml']:.2f} ml" if i<5 else f"{frames[t]['variance']:.6f}"
            assert p.inner_text('#big') == expected.replace('.', ','), (i, t)
        p.click('#start')
        assert p.inner_text('output') == '0,0 s'
        p.click('#history', position={'x': 155, 'y': 45})
        assert p.inner_text('output') != '0,0 s'
    p.click('#start')
    p.select_option('#speed', '4')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value>12')
    p.click('#play')
    assert p.evaluate('document.body.scrollHeight<=innerHeight')
    p.locator('nav button').nth(2).click()
    assert p.evaluate('document.querySelector("img").naturalWidth>0')
    before = p.inner_text('.labels')
    p.select_option('#distance', '10')
    assert before != p.inner_text('.labels')
    p.set_viewport_size({'width': 1130, 'height': 768})
    for i in [2, 1, 0]:
        p.locator('nav button').nth(i).click()
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
    print('Offline OK')
