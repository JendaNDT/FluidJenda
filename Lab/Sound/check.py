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
    p.set_content((root/'Zvuk.html').read_text(encoding='utf-8'), timeout=60000)
    assert not errors, errors
    p.wait_for_function('document.querySelector("audio").readyState>=2')
    assert p.evaluate('audio.duration')==56
    for i,case in enumerate(CASES):
        p.locator('nav button').nth(i).click()
        rows = load(root,case+'-120-20')
        for ms in (450,1530,3125,5170,7540):
            p.locator('#seek').evaluate('(e,t)=>{e.value=t;e.dispatchEvent(new Event("input"))}', ms)
            k = int(ms/1000*120)
            assert int(p.inner_text('#active'))==rows[k]['active']
            assert abs(p.evaluate('audio.currentTime')-i*8-ms/1000)<.02
            assert p.evaluate('document.body.scrollHeight<=innerHeight')
            if ms==3125 and i==0:
                p.screenshot(path=str(root/'viewer.png'))
        p.click('#restart')
        p.click('#play')
        p.wait_for_function('playing && local>.07')
        p.click('#play')
        assert p.evaluate('audio.paused && local<2')
    p.click('#loop')
    p.evaluate('seek(6,7.88)')
    p.click('#play')
    p.wait_for_function('mode===6 && local<1 && playing')
    p.click('#play')
    p.click('#loop')
    p.evaluate('seek(1,7.88)')
    p.click('#play')
    p.wait_for_function('mode===2 && playing')
    p.click('#play')
    p.set_viewport_size({'width':1130, 'height':768})
    for i in range(len(CASES)):
        p.locator('nav button').nth(i).click()
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
    print('Offline stereo, seven tracks, loop and transition OK')
