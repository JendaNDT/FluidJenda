"""Offline desktop acceptance test. Requires Playwright and Chromium."""
from pathlib import Path
import sys
import csv
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with (root/'bodies.csv').open() as stream:
    samples=list(csv.DictReader(stream))
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':845},offline=True)
    p.set_default_timeout(12000)
    errors=[]
    p.on('pageerror',lambda err:(print(str(err),flush=True),errors.append(str(err))))
    p.set_content((root/'Telesa.html').read_text(encoding='utf-8'),timeout=30000)
    p.wait_for_selector('main:visible')
    p.screenshot(path=str(root/'viewer.png'))
    for i in range(6):
        p.locator('nav button').nth(i).click()
        assert p.locator('nav button').nth(i).get_attribute('aria-pressed')=='true'
        for mode in [1,2,0]:
            p.select_option('#mode',index=mode)
            assert p.inner_text('#view')==('řez' if mode==2 else 'pohled shora')
        p.click('#reset')
        assert p.inner_text('output')=='0,000 s'
        p.click('#chart',position={'x':165,'y':60})
        p.locator('#seek').press('End')
        r=samples[121*i+120]
        assert p.inner_text('#rise')==f"{float(r['mean_m'])*1e3:.3f} mm".replace('.',',')
        if i==1:
            assert p.inner_text('#state')=='Kámen na dně'
            p.select_option('#mode',index=2)
            p.screenshot(path=str(root/'section.png'))
        if i>=2:
            assert p.inner_text('#state')=='Volný dojezd'
            assert p.inner_text('#speedText')==f"{100*float(r['speed_m_s']):.2f} cm/s".replace('.',',')
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value<120')
    p.click('#play')
    assert not errors,errors
    browser.close()
    print('Offline OK')
