"""Desktop playback check. Pass the data directory and path to Chromium."""
from pathlib import Path
import sys
import csv
from playwright.sync_api import sync_playwright
root=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':865},offline=True)
    p.set_default_timeout(7000)
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.set_content((root/'Prepad.html').read_text(encoding='utf-8'),timeout=30000)
    assert not errors,errors
    p.screenshot(path=str(root/'viewer.png'),full_page=True)
    for i in range(3):
        p.locator('nav button').nth(i).click()
        with (root/str(i)/'flow.csv').open() as stream:
            row=list(csv.DictReader(stream))[30]
        assert p.inner_text('output')=='1,00 s'
        assert p.inner_text('#in')==f"{float(row['flying_ml']):.2f} ml".replace('.',',')
        assert p.inner_text('#groups')==row['water']+' / '+row['groups']
        for field in ['air','spray','foam']:
            p.click('#'+field)
            assert p.inner_text('#stock')=='30,00 ml'
            p.click('#'+field)
        p.locator('#seek').press('End')
        assert p.inner_text('#done')=='90,00 ml'
        assert p.inner_text('#count')=='0'
        p.click('#start')
        assert p.inner_text('#stock')=='90,00 ml'
        p.click('#history',position={'x':120,'y':20})
        assert p.inner_text('#stock')!='90,00 ml'
        p.locator('#seek').evaluate('(e)=>{e.value=30;e.dispatchEvent(new Event("input"))}')
        assert p.evaluate('document.body.scrollWidth <= innerWidth')
    p.select_option('#speed',value='1')
    p.click('#play')
    p.wait_for_function('document.querySelector("#seek").value>38')
    p.click('#play')
    p.set_viewport_size({'width':1130,'height':768})
    assert p.evaluate('document.body.scrollWidth <= innerWidth')
    assert not errors,errors
    browser.close()
    print('Offline OK')
