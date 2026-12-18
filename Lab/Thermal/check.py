"""Offline desktop playback and numeric spot checks in Chromium."""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright
from compare import CASES, load

root = Path(sys.argv[1]).resolve()
with sync_playwright() as pw:
    browser = pw.chromium.launch(headless=True, executable_path=sys.argv[2] if len(sys.argv)>2 else None,
                                 args=['--disable-gpu', '--disable-dev-shm-usage', '--disable-background-networking'])
    p = browser.new_page(viewport={'width': 1366, 'height': 920}, offline=True)
    p.set_default_timeout(10000)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((root/'Teplo.html').read_text(encoding='utf-8'), timeout=30000)
    assert not errors, errors
    p.screenshot(path=str(root/'viewer.png'), full_page=True)
    for mode in CASES:
        p.locator('[data-key='+mode+']').click()
        for hz in (20, 40):
            p.select_option('#hz', str(hz))
            key = mode+str(hz)
            frames = load(root, key)
            for t in (0, 150, 300, 600):
                p.locator('#seek').evaluate('(e,t)=>{e.value=t;e.dispatchEvent(new Event("input"))}', t)
                expected = f"{frames[t]['water_K']-273.15:.2f} °C".replace('.', ',')
                assert p.inner_text('#temp') == expected, (key, t, expected, p.inner_text('#temp'))
                assert p.evaluate('document.body.scrollHeight<=innerHeight')
                if t==300 and mode=='melt':
                    assert '50,00 g' in p.text_content('#tank')
                if t==600 and mode=='closed':
                    assert '19 × 0,1 g' in p.inner_text('#subtitle')
            p.click('#start')
            assert p.inner_text('output') == '0,0 s'
            p.click('#plot', position={'x':155, 'y':45})
            assert p.inner_text('output') != '0,0 s'
    p.click('#start')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value>12')
    p.click('#play')
    p.click('#reference')
    assert p.evaluate('document.querySelector("img").naturalWidth===1500')
    p.set_viewport_size({'width':1130, 'height':768})
    for mode in CASES:
        p.locator('[data-key='+mode+']').click()
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
    print('Offline OK')
