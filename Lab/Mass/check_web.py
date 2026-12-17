"""Offline phone controls, measurement tables and original particle coordinates."""
import base64
import shutil
import struct
from playwright.sync_api import sync_playwright
from series import archive, audit, build, cases, filename, frames, gap, masses, runs, sink


def number(text):
    return float(text.split()[0].replace('−','-').replace(',','.'))


def check_trace(page,d,r,g,rows,steps):
    trace = page.evaluate('([k,g])=>data[k][g]', [d+str(r),g])
    assert trace['steps']==steps
    assert len(trace['rows'])==frames+1
    ref = sink.inspect(sink.archive,d,r)
    base = sink.release(d)
    source = (sink.runs/(sink.filename(d,r)+'.bin')).read_bytes().split(b'\xff\xff')
    raw = source[300:-1] if g==2356 else [source[300]] + (
        runs/(filename(d,r,g)+'.bin')).read_bytes().split(b'\xff\xff')[:-1]
    assert len(raw) == len(rows) == frames+1
    for i,shown in enumerate(trace['rows']):
        assert shown['shift_mm']==rows[i]['shift_mm']
        assert shown['velocity_mm_s']==rows[i]['velocity_mm_s']
        samples = rows[max(i-11,1):i+1] if i else ref[base-11:base+1]
        for k in ('bottom_N','top_N','water_N','layer_mm_s'):
            gap.near(shown[k],sum(a[k] for a in samples)/len(samples),1e-7)
        coords = base64.b64decode(shown['section'],validate=True)
        points = [(a+1300,b) for a,b in struct.iter_unpack('<HH',coords)]
        assert points and points == [(x,z) for x,z in struct.iter_unpack('<HH',raw[i])
                                     if abs(x-1650)<=350 and z<=800]


def check_case(page,d,r,data,impulses):
    old = page.evaluate('frame')
    page.locator('#way button').nth(int(d=='up')).tap()
    page.locator('#radius button').nth(int(r==38)).tap()
    assert page.evaluate('selection()') == d+str(r) and page.evaluate('frame')==old
    for g in masses:
        check_trace(page,d,r,g,data[d,r,g],impulses[d,r,g])
    slider = page.locator('#sub')
    slider.press('Home')
    for index in range(8):
        if index:
            slider.press('ArrowRight')
        cells = page.locator('#steps .grid').nth(3).locator('b').all_text_contents()
        assert len(cells)==3
        for g,cell in zip(masses,cells):
            step = impulses[d,r,g][index]
            gap.near(number(cell),1000*step['water_Ns']-g*9.81*step['dt_s'],.000501)
    assert page.evaluate('frame')==old
    for mode in range(4):
        page.locator('nav button').nth(mode).tap()
        for span in range(3):
            page.locator('#span').select_option(str(span))
            page.locator('#chart').tap()
            assert page.evaluate('''([m,v])=>{
                const [lo,hi]=views[v],key=selection(),[a,b]=domain(key,m,v);
                return view===v && tab===m && frame>lo && frame<hi &&
                  !/(NaN|undefined|Infinity)/.test(document.body.innerText) &&
                  masses.every((_,j)=>series(key,j).slice(lo,hi+1).every(row=>{
                    const n=measure(row,j,m);return n>=a && n<=b
                  }))
            }''',[mode,span])
        page.locator('#jump').tap()
        assert page.evaluate('view===0 && frame===120')
        page.locator('#start').tap()
        assert page.evaluate('frame===0')
        page.locator('#scrub').press('End')
        assert page.evaluate('frame===600')
        if mode==0:
            page.screenshot(path=build/f'look-{d}-{r}.png',full_page=True)
    for start in range(0,frames+1,60):
        page.evaluate('start=>{for(let i=start;i<=Math.min(start+59,limit);++i) draw(i,selection())}',start)


def check_layout(page):
    for w in (320,360,844,1280,390):
        page.set_viewport_size(dict(width=w,height=844))
        for mode in range(4):
            page.locator('nav button').nth(mode).tap()
            assert page.evaluate('''()=>document.documentElement.scrollWidth<=innerWidth &&
                [...document.querySelectorAll('.grid b,button')].every(e=>e.scrollWidth<=e.clientWidth+1)
            '''), (w,mode)


if __name__ == '__main__':
    data, impulses = audit(archive)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=390,height=844),offline=True,has_touch=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((build/'Hmotnost.html').read_text(encoding='utf-8'),timeout=60000)
        assert not errors,errors
        assert page.evaluate('frame===600 && selection()==="down48" && tab===0')
        for d,r in cases:
            check_case(page,d,r,data,impulses)
        for row in page.locator('#history button').all():
            row.tap()
            key = page.evaluate('selection()')
            assert page.evaluate('frame===600 && view===0')
            cells = row.locator('b').all_text_contents()
            assert len(cells)==3
            for g,cell in zip(masses,cells):
                gap.near(number(cell),data[key[:-2],int(key[-2:]),g][-1]['shift_mm'],.000501)
        check_layout(page)
        page.locator('#speed').select_option('2')
        page.locator('#play').tap()
        page.wait_for_function('frame>from')
        page.locator('#play').tap()
        assert page.evaluate('!playing')
        page.locator('#span').select_option('1')
        page.locator('#play').tap()
        page.wait_for_function('frame===60 && !playing')
        page.locator('#end').tap()
        assert page.evaluate('frame===600 && view===0')
        assert not errors,errors
        print('7212 sections, 96 initial steps, 4 tabs, 3 ranges and 5 viewport widths checked offline')
        browser.close()
