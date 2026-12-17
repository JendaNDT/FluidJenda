"""Reconcile both measured movies with the archive and test offline desktop use."""
import base64
import shutil
import struct
from playwright.sync_api import sync_playwright
from series import (archive, audit, branches, build, cases, control_folder, end, filename,
                    near, runs, trip)
from Lab.Return.trace_check import number


def trace_check(page,d,r,b,data,steps):
    trace = page.evaluate('([d,r,b])=>data[b][r][d]',[d,r,b])
    source = control_folder(d)/f'{r}-still.csv.bin'
    original = source.read_bytes().split(b'\xff\xff')[:-1][trip.release-1:]
    raw = original if b=='keep' else [original[0],*(runs/(filename(d,r,'zero')+'.bin')).read_bytes().split(b'\xff\xff')[:-1]]
    assert trace['steps']==steps and len(raw)==len(trace['rows'])==len(data)==end+1
    for shown,row,section in zip(trace['rows'],data,raw,strict=True):
        for k in ('shift_mm','velocity_mm_s','layer_mm_s','rms_mm_s','water_N','bottom_N','top_N','density_N','contact_N'):
            assert shown[k]==row[k]
        decoded = base64.b64decode(shown['section'],validate=True)
        points = [(a+1300,b) for a,b in struct.iter_unpack('<HH',decoded)]
        assert points and points==[(x,z) for x,z in struct.iter_unpack('<HH',section)
                                   if abs(x-1650)<=350 and z<=800]


def controls(page):
    press = page.keyboard.press
    page.locator('#start').click()
    press('Space')
    page.wait_for_function('playing && frame>0')
    press('Space')
    assert page.evaluate('!playing')
    for phase in range(4):
        press(str(phase+1))
        assert page.evaluate('n=>view===n && frame===views[n][0]',phase)
        press('ArrowRight')
        assert page.evaluate('frame===views[view][0]+1')
        press('Shift+ArrowLeft')
        assert page.evaluate('frame===views[view][0]')
        press('Shift+ArrowRight')
        assert page.evaluate('frame===views[view][0]+60')
        press('End')
        assert page.evaluate('frame===views[view][1]')
        press('Home')
        assert page.evaluate('frame===views[view][0]')
    press('u')
    assert page.evaluate('view===0 && frame===0 && !relative')
    press('r')
    assert page.evaluate('relative')
    press('r')
    page.locator('#sub').press('Home')
    press('ArrowRight')
    assert page.evaluate("el('sub').value==='2' && frame===0 && !relative")
    page.locator('#phase button').nth(1).click()
    assert page.evaluate("el('speed').value==='.1'")
    page.locator('#speed').select_option('2')
    page.locator('#play').click()
    page.wait_for_function('!playing && frame===60')
    page.locator('#start').click()
    assert page.evaluate("view===0 && frame===0 && el('speed').value==='1'")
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


def cells(locator,a,b):
    fields = locator.locator('b').all_text_contents()
    assert len(fields)==3
    for actual,expected in zip(fields,[a,b,b-a]):
        near(number(actual),expected,.00005001)


def check_pair(page,d,r,data,steps):
    slider = page.locator('#sub')
    slider.press('Home')
    for i in range(8):
        if i:
            slider.press('ArrowRight')
        impulses = [steps[d,r,b][i] for b in branches]
        cells(page.locator('#steps .grid').nth(3),
              *(1000*(s['water_Ns']-trip.weight*s['dt_s']) for s in impulses))
    page.locator('#mode button').nth(3).click()
    page.locator('#jump').click()
    cells(page.locator('#metrics .grid').nth(1),data[d,r,'keep'][0]['rms_mm_s'],0)
    for phase in range(4):
        page.locator('#phase button').nth(phase).click()
        page.locator('#chart').click()
        for mode in range(4):
            page.locator('#mode button').nth(mode).click()
            for diff in (False,True):
                i,values = page.evaluate('''([m,v,x,r,d])=>{
                    const [lo,hi]=views[v],[a,b]=domain(r,path,m,v,x);
                    if(view!==v || relative!==x || tab!==m || radius!==r || paths[path]!==d ||
                       frame<=lo || frame>=hi || /(NaN|undefined|Infinity)/.test(document.body.innerText))
                       throw Error('control mismatch');
                    for(let j=0;j<2;j++)for(let k=lo;k<=hi;k++){
                        const n=measure(r,path,j,k,m,x);
                        if(!(n>=a && n<=b))throw Error('graph range');
                    }
                    return [frame,[0,1].map(j=>measure(r,path,j,frame,m,x))]
                }''',[mode,phase,diff,r,d])
                k = ('shift_mm','velocity_mm_s','water_N','rms_mm_s')[mode]
                a,b = [data[d,r,key][i][k]-(trip.weight if mode==2 else 0) for key in branches]
                cells(page.locator('#metrics .grid').nth(1),a,b)
                near(values[0],0 if diff else a,1e-8)
                near(values[1],(b-a)*(1000 if mode==0 else 1) if diff else b,1e-8)
                page.locator('#ref').click()


if __name__=='__main__':
    data,steps,_ = audit(archive)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=1440,height=900),offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((build/'Rychlosti.html').read_text(encoding='utf-8'),timeout=60000)
        assert not errors,errors
        assert page.evaluate('radius===38 && path===1 && tab===0 && view===0 && frame===limit')
        page.screenshot(path=build/'desktop.png',full_page=True)
        page.keyboard.press('r')
        page.screenshot(path=build/'delta.png',full_page=True)
        page.keyboard.press('r')
        controls(page)
        layout(page)
        for i,(d,r) in enumerate(cases):
            before = page.evaluate('frame')
            page.locator('#radius button').nth(i//2).click()
            page.locator('#path button').nth(i%2).click()
            assert page.evaluate('frame')==before
            for b in branches:
                trace_check(page,d,r,b,data[d,r,b],steps[d,r,b])
            check_pair(page,d,r,data,steps)
            row = page.locator('#history button').nth(i)
            cells(row,*(data[d,r,b][-1]['shift_mm'] for b in branches))
            row.click()
            assert page.evaluate('([r,d])=>radius===r && paths[path]===d && view===0 && frame===limit && tab===0 && !relative',[r,d])
        assert not errors,errors
        print('4808 sections, 64 first steps, 128 graph configurations, keyboard and mouse at 5 desktop sizes verified')
        browser.close()
