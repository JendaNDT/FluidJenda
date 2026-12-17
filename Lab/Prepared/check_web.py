"""Check the offline player against the archived force traces in Chromium."""
import shutil
from playwright.sync_api import sync_playwright
from series import archive, audit, build, close, levels, calibration
from Lab.Calibration.series import radii, tables, target, ticks


def compare(strings,values):
    assert len(strings)==len(values)
    for label,value in zip(strings,values):
        close(float(label.removesuffix(' N').replace(',','.')),value,.000501)


def verify(page):
    sets = [calibration.audit(calibration.archive),audit(archive)]
    close(page.evaluate('data.reference'),target)
    for radius in radii:
        for route in ['down','up','diff']:
            readings = page.evaluate("""([radius,route])=>{
              choose(radius,route,0,0);
              return Array.from({length:48},(_,j)=>{
                step(j);
                return all('.keys b').map(x=>x.textContent)
              })
            }""",[radius,route])
            assert len(readings)==ticks
            for j,row in enumerate(readings):
                compare(row,[abs(data['up',radius,p][j]-data['down',radius,p][j])
                             if route=='diff' else data[route,radius,p][j] for data in sets for p in levels])
    summaries = [list(tables(data))[-1][2] for data in sets]
    for w in range(3):
        page.click(f'[data-w="{w}"]')
        compare([x for cell in page.locator('tbody td').all_text_contents() for x in cell.split(' → ')],
                [summary[j][i] for j in range(w,9,3) for i in [3,5,6,7] for summary in summaries])
    for width,height in [(1024,768),(1280,720),(1366,768),(1440,900),(1920,1080)]:
        page.set_viewport_size(dict(width=width,height=height))
        page.evaluate("choose(38,'up',0,47)")
        assert page.evaluate("""document.documentElement.scrollWidth<=innerWidth &&
                              el('tbody').getBoundingClientRect().bottom<=innerHeight""")
        page.click('#start')
        assert page.evaluate('k')==0
        for key in ['ArrowRight','ArrowRight','ArrowLeft','ArrowUp','r']:
            page.keyboard.press(key)
        assert page.evaluate('[k,d,r]')==[1,'down',48]
        page.keyboard.press('d')
        page.locator('canvas').last.click()
        page.keyboard.press('z')
        assert page.evaluate("zoom && el('#ref').textContent.includes('měřítko')")
        page.click('#zoom')
        assert not page.evaluate('zoom')
        assert page.evaluate("d==='diff' && k>=21 && k<=24")
        page.keyboard.press('Home')
        assert page.evaluate('k')==0
        page.keyboard.press('End')
        page.keyboard.press('ArrowLeft')
        assert page.evaluate('k')==46
        page.keyboard.press('Space')
        page.wait_for_function('k===47 && timer===null',timeout=3000)
        page.click('[data-r="38"]')
        page.click('[data-d="up"]')
        page.locator('input').fill('13')
        assert page.evaluate('[r,d,k]')==[38,'up',12]


if __name__=='__main__':
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True)
        errors = []
        page.on('pageerror',errors.append)
        page.on('request',lambda request: errors.append(request.url))
        page.set_content((build/'Priprava.html').read_text(encoding='utf-8'))
        verify(page)
        assert not errors,errors
        browser.close()
        print('1728 readings, 72 statistics and 5 desktop sizes verified offline')
