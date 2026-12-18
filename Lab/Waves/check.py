"""Offline desktop acceptance test. Requires Playwright and Chromium."""
from pathlib import Path
import sys
import csv
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with (root/'waves.csv').open() as stream:
    samples=list(csv.DictReader(stream))
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':845},offline=True)
    p.set_default_timeout(12000)
    errors=[]
    p.on('pageerror',lambda err:(print(str(err),flush=True),errors.append(str(err))))
    p.set_content((root/'Vlny.html').read_text(encoding='utf-8'))
    p.wait_for_selector('main:visible')
    p.screenshot(path=str(root/'viewer.png'))
    assert p.locator('nav button').count()==8
    for i in range(8):
        p.locator('nav button').nth(i).click()
        assert p.locator('nav button').nth(i).get_attribute('aria-pressed')=='true'
        p.locator('#map').click(position={'x':90,'y':70})
        p.locator('#map').press('ArrowRight')
        p.locator('#chart').click(position={'x':170,'y':40})
        p.select_option('#mode',index=1)
        p.select_option('#chartMode',index=1)
        p.select_option('#mode',index=0)
        p.locator('#reset').click()
        assert p.locator('#frame').input_value()=='0'
        p.locator('#frame').press('End')
        s=i if i<7 else 9
        expected=float(samples[s*121+120]['time_s'])
        assert p.locator('#pos').inner_text()==f'{expected:.3f} s'.replace('.',',')
        if i==6:
            for j in range(3):
                p.locator('#fluids button').nth(j).click()
                assert p.locator('#frame').input_value()=='120'
                assert p.locator('#fluids button').nth(j).get_attribute('aria-pressed')=='true'
                assert p.locator('#energy').inner_text().endswith(('µJ','nJ'))
    p.select_option('#speed',index=2)
    p.locator('#play').click()
    p.wait_for_function('Number(document.querySelector("#frame").value)>3 && Number(document.querySelector("#frame").value)<120')
    p.locator('#play').click()
    assert p.locator('#play').inner_text()=='Přehrát'
    for w,h in [(1280,720),(1366,865),(1920,1080)]:
        p.set_viewport_size(dict(width=w,height=h))
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
    assert not errors,errors
    print('OK · offline, 8 experiments, 3 fluids, timeline, probe and charts')
    browser.close()
