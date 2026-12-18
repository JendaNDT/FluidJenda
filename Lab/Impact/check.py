"""Offline desktop acceptance test. Requires Playwright and Chromium."""
from pathlib import Path
import sys
import csv
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with (root/'impact.csv').open() as stream:
    samples=list(csv.DictReader(stream))
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':845},offline=True)
    p.set_default_timeout(12000)
    errors=[]
    p.on('pageerror',lambda err:(print(str(err),flush=True),errors.append(str(err))))
    p.set_content((root/'Dopad.html').read_text(encoding='utf-8'),timeout=30000)
    p.wait_for_selector('#events button')
    p.screenshot(path=str(root/'viewer.png'))
    for i,count in enumerate((1,10,1,0)):
        p.locator('nav button').nth(i).click()
        assert p.locator('#events button').count()==count
        for j in range(count):
            p.locator('#events button').nth(j).click()
            n=int(p.locator('#seek').input_value())
            hits=int(samples[i*121+n]['hits'])
            assert hits>=j+1 and p.locator('#hits').inner_text().endswith(f'{hits} / {count}')
            assert p.inner_text('#detail').startswith(f'Dopad #{j+1} ·')
        for m in (1,2,3,0):
            p.select_option('#mode',index=m)
            assert ('Uzavřená' in p.inner_text('#legend'))==(m==3)
        p.click('#reset')
        assert p.inner_text('#rise')=='0,00 µm'
        p.click('#chart',position={'x':145,'y':65})
        p.locator('#seek').press('End')
        expected=float(samples[121*i+120]['base_m'])*1e6
        assert p.inner_text('#rise')==f'{expected:.2f} µm'.replace('.',',')
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value<120')
    p.click('#play')
    assert not errors,errors
    browser.close()
    print('Offline OK')
