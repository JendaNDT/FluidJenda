"""Check pressure and force displays against raw frames in offline Chromium."""
import shutil
from playwright.sync_api import sync_playwright
from series import archive, audit, tables, area, build, cases, durations, baseline, turn


def compare(labels,values,tol=.000501):
    assert len(labels)==len(values)
    for label,value in zip(labels,values):
        shown = float(label.split()[0].replace(',','.').replace('−','-'))
        assert abs(shown-value)<tol,(shown,value)


def check(page):
    data = audit(archive)
    _,_,rows = next(tables(data))
    lookup = {(d,round(r*10),round(u*1000),t,ms):[f,p] for d,r,t,u,ms,f,_,p,*_ in rows}
    for d,r in cases:
        for q in (0,1):
            page.click(f'[data-q="{q}"]')
            for t in durations:
                count = 300+2*turn(t)
                shown = page.evaluate("""([d,r,t])=>{
                  choose(r,d,t,5000,false,1);
                  return Array.from({length:end()},(_,i)=>{
                    step(i+1);
                    return all('.key strong').map(x=>x.textContent)
                  })
                }""",[d,r,t])
                assert len(shown)==count
                for i,labels in enumerate(shown):
                    frames = [data[d,r,u,t][i] for u in (2500,0,-2500)]
                    compare(labels,[row['bottom_N']/area if q else row['water_N'] for row in frames],
                            .005001 if q else .000501)
            for ms in baseline.windows:
                page.click(f'[data-w="{ms}"]')
                assert page.evaluate('k-back()')==ms*60//1000
                expected = []
                for t in durations:
                    c,x,y = [lookup[d,r,u,t,ms][q] for u in (0,2500,-2500)]
                    expected.extend([c,x,x-c,y,y-c,abs(x-y)])
                compare(page.locator('tbody td').all_text_contents(),expected)
    for width,height in [(1024,768),(1280,720),(1366,768),(1440,900),(1920,1080)]:
        page.set_viewport_size(dict(width=width,height=height))
        page.evaluate("q=1;choose(38,'down',150,5000,true,318)")
        assert page.evaluate("""document.documentElement.scrollWidth<=innerWidth &&
                              el('tbody').getBoundingClientRect().bottom<=innerHeight""")
        page.click('#start')
        for key in ['ArrowRight','ArrowDown','r','3','t']:
            page.keyboard.press(key)
        assert page.evaluate('[k,d,r,a,q]')==[74,'up',48,600,0]
        page.keyboard.press('z')
        page.click('canvas')
        assert page.evaluate('!zoom && k>=176 && k<=190')
        page.keyboard.press('Home')
        assert page.evaluate('k')==1
        page.keyboard.press('End')
        page.keyboard.press('ArrowLeft')
        assert page.evaluate('k')==371
        page.keyboard.press('Space')
        page.wait_for_function('k===372 && timer===null',timeout=3000)
        page.click('[data-a="300"]')
        assert page.evaluate('k')==336
        page.locator('input').fill('13')
        page.click('#mode')
        assert page.evaluate('k===37 && zoom')


if __name__=='__main__':
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True)
        errors = []
        page.on('pageerror',errors.append)
        page.on('request',lambda request: errors.append(request.url))
        page.set_content((build/'Tempo.html').read_text(encoding='utf-8'))
        check(page)
        assert not errors,errors
        browser.close()
        print('24624 readings, 432 cells and 5 desktop sizes verified')
