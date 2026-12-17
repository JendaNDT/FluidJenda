"""Audit both histories, plotted values and keyboard/mouse handling offline."""
import shutil
from playwright.sync_api import sync_playwright
from series import archive, audit, approaches, build, runs, trip
from Lab.Return.trace_check import check_trace, number


def controls(page):
    press = page.keyboard.press
    page.locator('#start').click()
    press('Space')
    page.wait_for_function('playing && frame>0')
    press('Space')
    assert page.evaluate('!playing')
    for phase in range(5):
        press(str(phase+1))
        assert page.evaluate('n=>view===n && frame===views[n][0]',phase)
        press('ArrowRight')
        assert page.evaluate('frame===views[view][0]+1')
        press('Shift+ArrowLeft')
        assert page.evaluate('frame===views[view][0]')
        press('Shift+ArrowRight')
        assert page.evaluate('frame===Math.min(views[view][0]+60,views[view][1])')
        press('End')
        assert page.evaluate('frame===views[view][1]')
        press('Home')
        assert page.evaluate('frame===views[view][0]')
    assert page.evaluate("view===4 && frame===release && el('speed').value==='.1'")
    page.evaluate("document.body.dispatchEvent(new KeyboardEvent('keydown',{key:'ě',code:'Digit2',bubbles:true}))")
    assert page.evaluate('view===1 && frame===0')
    press('u')
    assert page.evaluate('frame===release && !relative')
    press('r')
    assert page.evaluate('relative')
    press('r')
    page.locator('#sub').press('Home')
    press('ArrowRight')
    assert page.evaluate("el('sub').value==='2' && frame===release && !relative")
    page.locator('#phase button').nth(1).click()
    page.locator('#speed').select_option('2')
    page.locator('#play').click()
    page.wait_for_function('!playing && frame===back')
    page.locator('#start').click()
    assert page.evaluate("view===0 && frame===0 && el('speed').value==='1'")
    page.locator('#jump').click()
    assert page.evaluate('frame===release')
    page.locator('#end').click()
    assert page.evaluate('frame===limit')


def layout(page):
    for w,h in [(1024,768),(1280,720),(1366,768),(1920,1080),(1440,900)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert page.evaluate("""()=>{
            const box=id=>el(id).getBoundingClientRect();
            return box('scene').right<box('chart').left && box('play').bottom<=innerHeight &&
                   box('chart').bottom<=innerHeight && box('scene').width>420
        }"""),(w,h)
        for mode in range(4):
            page.locator('#mode button').nth(mode).click()
            assert page.evaluate('''()=>document.documentElement.scrollWidth<=innerWidth &&
                [...document.querySelectorAll('.grid b,button')].every(e=>e.scrollWidth<=e.clientWidth+1)
            '''), (w,mode)


def cells(locator,a,b,precision=3):
    fields = locator.locator('b').all_text_contents()
    assert len(fields)==3
    for actual,expected in zip(fields,[a,b,b-a]):
        trip.gap.near(number(actual),expected,.5*10**(-precision)+1e-7)


def inspect(page,groups,r,p):
    key = r,p
    for d,folder in [('down',trip.runs),('up',runs)]:
        trace = page.evaluate('([d,r,p])=>data[d][r][p]',[d,r,p])
        data,steps = groups[d]
        check_trace(trace,r,p,data[key],steps[key],folder)
    slider = page.locator('#sub')
    slider.press('Home')
    for i in range(8):
        if i:
            slider.press('ArrowRight')
        steps = [groups[d][1][key][i] for d in approaches]
        cells(page.locator('#steps .grid').nth(3),
              *(1000*(s['water_Ns']-trip.weight*s['dt_s']) for s in steps))
    for phase in range(5):
        page.locator('#phase button').nth(phase).click()
        page.locator('#chart').click()
        for mode in range(4):
            page.locator('#mode button').nth(mode).click()
            for diff in (False,True):
                i = page.evaluate('''([m,v,x,r,p])=>{
                    const [lo,hi]=views[v],[a,b]=domain(r,path,m,v,x);
                    if(view!==v || relative!==x || tab!==m || radius!==r || paths[path]!==p ||
                       frame<=lo || frame>=hi || /(NaN|undefined|Infinity)/.test(document.body.innerText))
                       throw Error('control mismatch');
                    for(let j=0;j<2;j++)for(let k=lo;k<=hi;k++){
                        const n=measure(r,path,j,k,m,x);
                        if(!(n>=a && n<=b))throw Error('graph range');
                    }
                    return frame
                }''',[mode,phase,diff,r,p])
                def value(d,path):
                    rows = groups[d][0][r,path]
                    if mode<2:
                        return rows[i][('shift_mm','velocity_mm_s')[mode]]
                    lo = i-1 if i<=trip.back else max(i-12,trip.back if i<=trip.release else trip.release)
                    mean = trip.mean(rows,'water_N' if mode==2 else 'layer_mm_s',lo,i)
                    return mean-(trip.weight if mode==2 else 0)
                cells(page.locator('#metrics .grid').nth(1),
                      *(value(d,p)-(value(d,'still') if diff else 0) for d in approaches),
                      precision=4 if mode==2 else 3)
                page.locator('#ref').click()


if __name__=='__main__':
    groups = audit(archive)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=1440,height=900),offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((build/'Prijezd.html').read_text(encoding='utf-8'),timeout=60000)
        assert not errors,errors
        assert page.evaluate('radius===38 && path===2 && tab===0 && view===3 && frame===limit')
        page.screenshot(path=build/'desktop.png',full_page=True)
        page.keyboard.press('r')
        page.keyboard.press('5')
        for index,r in enumerate(trip.radii):
            page.locator('#radius button').nth(index).click()
            data = groups['up'][0]
            cross = next(i for i in range(trip.release+1,trip.release+61)
                         if data[r,'dip'][i]['gap_mm']>data[r,'still'][i]['gap_mm'])
            page.evaluate('i=>seek(i-1)',cross)
            for i in (cross-1,cross):
                if i==cross:
                    page.keyboard.press('ArrowRight')
                assert page.evaluate('i=>frame===i && view===4 && relative && tab===0',i)
                cells(page.locator('#metrics .grid').nth(1),
                      *(groups[d][0][r,'dip'][i]['gap_mm']-groups[d][0][r,'still'][i]['gap_mm'] for d in approaches))
            page.screenshot(path=build/f'cross-{r}.png',full_page=True)
        page.keyboard.press('r')
        controls(page)
        layout(page)
        for ir,r in enumerate(trip.radii):
            page.locator('#radius button').nth(ir).click()
            for ip,p in enumerate(trip.directions):
                before = page.evaluate('frame')
                page.locator('#path button').nth(ip).click()
                assert page.evaluate('frame')==before
                inspect(page,groups,r,p)
                row = page.locator('#history button').nth(3*ir+ip)
                cells(row,*(groups[d][0][r,p][-1]['shift_mm'] for d in approaches))
                row.click()
                assert page.evaluate('([r,p])=>radius===r && paths[path]===p && view===3 && frame===limit && tab===0 && !relative',[r,p])
        assert not errors,errors
        print('11028 sections, 96 first steps, 240 graph configurations, keyboard and mouse at 5 desktop sizes verified')
        browser.close()
