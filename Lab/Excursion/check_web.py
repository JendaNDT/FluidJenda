"""Cross-check every offline frame and window and exercise the desktop controls."""
from playwright.sync_api import sync_playwright
import shutil
from series import archive, audit, build, end, hashes, amplitudes, windows, tables


def compare(strings,values):
    assert len(strings)==len(values)
    for label,value in zip(strings,values):
        shown = float(label.split()[0].replace(',','.').replace('−','-'))
        assert abs(shown-value)<.000501,(shown,value)


def check(page):
    data = audit(archive)
    _,_,cases = next(tables(data))
    lookup = {(d,round(r*10),round(u*1000),ms):force for d,r,u,ms,force,*_ in cases}
    for d,r in hashes:
        for amp in amplitudes:
            readings = page.evaluate("""([d,r,a])=>{
              choose(r,d,a,5000,false,1);
              return Array.from({length:318},(_,i)=>{
                step(i+1);
                return all('.key small,.key strong').map(x=>x.textContent)
              })
            }""",[d,r,amp])
            assert len(readings)==end
            for i,shown in enumerate(readings):
                expected = []
                for off in (amp,0,-amp):
                    row = data[d,r,off][i]
                    expected.extend([row['gap_mm']-47.5,row['water_N']])
                compare(shown,expected)
        for ms in windows:
            page.click(f'[data-w="{ms}"]')
            assert page.evaluate('k')==18+ms*60//1000
            expected = []
            for amp in amplitudes:
                c,x,y = [lookup[d,r,u,ms] for u in (0,amp,-amp)]
                expected.extend([c,x,x-c,y,y-c,abs(x-y)])
            compare(page.locator('tbody td').all_text_contents(),expected)
    for width,height in [(1024,768),(1280,720),(1366,768),(1440,900),(1920,1080)]:
        page.set_viewport_size(dict(width=width,height=height))
        page.evaluate("choose(38,'down',2500,5000,true,318)")
        assert page.evaluate("""document.documentElement.scrollWidth<=innerWidth &&
                              el('tbody').getBoundingClientRect().bottom<=innerHeight""")
        page.click('#start')
        assert page.evaluate('k')==19
        for key in ['ArrowRight','ArrowRight','ArrowLeft','ArrowDown','r','1']:
            page.keyboard.press(key)
        assert page.evaluate('[k,d,r,a]')==[20,'up',48,500]
        page.keyboard.press('z')
        page.click('canvas')
        assert page.evaluate('!zoom && k>=150 && k<=160')
        page.keyboard.press('Home')
        assert page.evaluate('k')==1
        page.keyboard.press('End')
        page.keyboard.press('ArrowLeft')
        assert page.evaluate('k')==317
        page.keyboard.press('Space')
        page.wait_for_function('k===318 && timer===null',timeout=3000)
        page.click('[data-r="38"]')
        page.click('[data-a="1000"]')
        page.click('[data-d="down"]')
        page.locator('input').fill('13')
        assert page.evaluate('[r,d,k,a]')==[38,'down',13,1000]
        page.click('#mode')
        assert page.evaluate('k===19 && zoom')


if __name__=='__main__':
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True)
        errors = []
        page.on('pageerror',errors.append)
        page.on('request',lambda request: errors.append(request.url))
        page.set_content((build/'Vychyleni.html').read_text(encoding='utf-8'))
        check(page)
        assert not errors,errors
        browser.close()
        print('3816 frames across 12 views, 216 table cells and 5 desktop sizes verified')
