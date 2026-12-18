"""Offline desktop acceptance test. Requires Playwright and Chromium."""
from pathlib import Path
import sys
import csv
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with (root/'resume.csv').open() as stream:
    samples=list(csv.DictReader(stream))
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':845},offline=True)
    p.set_default_timeout(12000)
    errors=[]
    p.on('pageerror',lambda err:(print(str(err),flush=True),errors.append(str(err))))
    p.set_content((root/'Provoz.html').read_text(encoding='utf-8'),timeout=30000)
    p.wait_for_selector('main:visible')
    p.screenshot(path=str(root/'viewer.png'))
    for i,r in enumerate(samples):
        p.locator('#cases button').nth(i).click()
        assert p.inner_text('#moment')==f"{int(r['start_tick'])/600:.3f} s".replace('.',',')
        assert p.inner_text('#result')=='Shodné soubory'
        for j in range(6):
            p.select_option('#signal',index=j)
            assert p.inner_text('#valueA').split()[-2:]==p.inner_text('#valueB').split()[-2:]
        p.click('#graph',position={'x':165,'y':60})
        p.click('#zoom')
        p.locator('#seek').press('End')
        assert p.inner_text('output')==f"{60+int(r['start_tick'])/600:.3f} s".replace('.',',')
        assert p.inner_text('#event')=='Obě dávky dopadly'
        p.click('#zoom')
        p.click('#back')
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value>50')
    p.click('#play')
    p.locator('nav button').nth(1).click()
    p.screenshot(path=str(root/'performance.png'),full_page=True)
    for i in range(1 if '--partial' in sys.argv else 3):
        p.locator('#modes button').nth(i).click()
        for j in range(3):
            p.select_option('#run',index=j)
            assert p.locator('tbody tr').count()==[7,8,3][i]
            assert '7200' in p.inner_text('#profileTitle')
            assert 'NaN' not in p.inner_text('main')
            assert p.evaluate('document.body.scrollWidth <= innerWidth')
    p.locator('nav button').first.click()
    assert p.locator('#graph').is_visible()
    assert not errors,errors
    browser.close()
    print('Offline OK')
