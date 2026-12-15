"""Offline checks for the same WASM build used in the mobile experiment."""
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2]/'build/pbf'
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    for width,height in [(360,800),(390,844),(1280,860)]:
        page = browser.new_page(viewport={'width':width,'height':height},
                                has_touch=width<500,offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((root/'Prelevani.html').read_text(encoding='utf-8'))
        page.wait_for_function('typeof view!=="undefined" && !!view')
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert page.evaluate('view[2]===1000 && view[5]===1 && !state')
        page.locator('#angle').press('ArrowRight')
        page.wait_for_function('view[1]===1')
        page.locator('#pause').click()
        assert page.evaluate('!state && id("deg").textContent==="1°"')
        page.locator('[data-a="60"]').click()
        page.wait_for_function('view[1]>2')
        page.locator('#reset').click()
        assert page.evaluate('!state && view[0]===0 && view[1]===0 && view[2]===1000')
        c = page.locator('#view').bounding_box()
        x,y = c['x']+c['width']*.45,c['y']+c['height']*.5
        page.mouse.move(x,y)
        page.mouse.down()
        page.mouse.move(x+50,y,steps=4)
        page.mouse.up()
        assert page.evaluate('yaw>.35')
        if width==390:
            page.locator('#reset').tap()
            page.locator('#empty').tap()
            page.wait_for_function('view[3]>80 && view[4]>0',timeout=45000)
            page.locator('#pause').tap()
            assert page.evaluate('!state && view[2]+view[3]+view[4]===1000 && view[5]===1')
            page.screenshot(path=str(root/'pour.png'))
            page.locator('#pause').tap()
            page.wait_for_function('view[0]>=2.25',timeout=45000)
            page.locator('#pause').tap()
            assert page.evaluate('view[4]===1000 && view[1]===120')
        assert not errors and not page.locator('#msg').inner_text(),errors
        print('OK',width,'x',height)
        page.close()
    browser.close()
