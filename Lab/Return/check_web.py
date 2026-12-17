"""Cross-check every embedded slice and exercise the desktop controls offline."""
import base64
import shutil
import struct
from playwright.sync_api import sync_playwright
from series import archive, audit, back, build, directions, end, filename, gap, radii, release, runs, weight


def number(text):
    return float(text.split()[0].replace('−','-').replace(',','.'))


def check_trace(page,r,p,rows,steps):
    trace = page.evaluate('([r,p])=>data[r][p]',[r,p])
    assert trace['steps']==steps
    raw = (runs/f'{r}.csv.bin').read_bytes().split(b'\xff\xff')[-2:-1]
    raw += (runs/(filename(r,p)+'.bin')).read_bytes().split(b'\xff\xff')[:-1]
    assert len(raw)==len(trace['rows'])==len(rows)==end+1
    for i,shown in enumerate(trace['rows']):
        for k in ('shift_mm','velocity_mm_s','below_ml'):
            assert shown[k]==rows[i][k]
        group = [rows[i]]
        if i>back:
            boundary = release if i>release else back
            group = rows[boundary+1:i+1][-12:]
        for k in ('bottom_N','top_N','water_N','layer_mm_s','contact_N','density_N'):
            gap.near(shown[k],sum(a[k] for a in group)/len(group),1e-7)
        coords = base64.b64decode(shown['section'],validate=True)
        points = [(a+1300,b) for a,b in struct.iter_unpack('<HH',coords)]
        assert points and points == [(x,z) for x,z in struct.iter_unpack('<HH',raw[i])
                                     if abs(x-1650)<=350 and z<=800]


def check_controls(page,r):
    # Try all 32 combinations of phase, metric and comparison mode.
    for view in range(4):
        page.locator('#phase button').nth(view).click()
        assert page.evaluate('v=>view===v && frame===views[v][0]',view)
        for mode in range(4):
            page.locator('nav button').nth(mode).click()
            page.locator('#chart').click()
            for compare in (False,True):
                assert page.evaluate('''([m,v,d,r])=>{
                    const [lo,hi]=views[v],[a,b]=domain(r,m,v,d);
                    return view===v && relative===d && tab===m && frame>lo && frame<hi &&
                        !/(NaN|undefined|Infinity)/.test(document.body.innerText) &&
                        paths.every((_,j)=>series(r,j).slice(lo,hi+1).every((row,k)=>{
                            const n=measure(r,j,lo+k,m,d);return n>=a && n<=b
                        }))
                }''',[mode,view,compare,r])
                fields = page.locator('#metrics .grid').nth(1).locator('b').all_text_contents()
                assert len(fields)==3
                vals = page.evaluate('''()=>paths.map(p=>{
                    const a=data[radius][p].rows[frame];
                    return [a.shift_mm,a.velocity_mm_s,a.water_N-19.86525,a.layer_mm_s][tab]
                })''')
                for text,v in zip(fields,vals):
                    gap.near(number(text),v-(vals[0] if compare else 0),.000051 if mode==2 else .000501)
                page.locator('#ref').click()
        page.locator('#scrub').press('End')
        assert page.evaluate('frame===views[view][1]')
    page.locator('#start').click()
    assert page.evaluate('frame===0 && view===0')
    page.locator('#jump').click()
    assert page.evaluate('frame===release')
    page.locator('#end').click()
    assert page.evaluate('frame===limit')


def check_keys(page):
    press = page.keyboard.press
    page.locator('#start').click()
    press('Space')
    page.wait_for_function('playing && frame>0')
    press('Space')
    assert page.evaluate('!playing')
    for n in range(4):
        press(str(n+1))
        assert page.evaluate('n=>view===n && frame===views[n][0]',n)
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
    page.evaluate("document.body.dispatchEvent(new KeyboardEvent('keydown',{key:'ě',code:'Digit2',bubbles:true}))")
    assert page.evaluate('view===1 && frame===0')
    press('u')
    assert page.evaluate('view===0 && frame===release && !relative')
    press('r')
    assert page.evaluate('relative')
    press('r')
    assert page.evaluate('!relative')
    page.locator('#compare').click()
    assert page.evaluate("view===3 && tab===0 && relative && frame===limit")
    press('r')
    press('u')
    page.locator('#sub').press('Home')
    press('ArrowRight')
    assert page.evaluate("el('sub').value==='2' && frame===release")
    page.locator('#phase button').nth(1).click()
    page.locator('#start').click()
    assert page.evaluate("view===0 && frame===0 && el('speed').value==='1'")


def check_layout(page):
    for w,h in [(1024,768),(1280,720),(1366,768),(1920,1080),(1440,900)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert page.evaluate("""()=>{
            const box=id=>el(id).getBoundingClientRect();
            return box('scene').right<box('chart').left && box('play').bottom<=innerHeight &&
                   box('chart').bottom<=innerHeight && box('scene').width>420
        }"""),(w,h)
        for mode in range(4):
            page.locator('nav button').nth(mode).click()
            assert page.evaluate('''()=>document.documentElement.scrollWidth<=innerWidth &&
                [...document.querySelectorAll('.grid b,button')].every(e=>e.scrollWidth<=e.clientWidth+1)
            '''), (w,mode)


if __name__=='__main__':
    data,steps = audit(archive)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=1440,height=900),offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((build/'Navrat.html').read_text(encoding='utf-8'),timeout=60000)
        assert not errors,errors
        assert page.evaluate('frame===limit && radius===48 && tab===0')
        for index,r in enumerate(radii):
            before = page.evaluate('frame')
            page.locator('#radius button').nth(index).click()
            assert page.evaluate('([i,r])=>frame===i && radius===r',[before,r])
            for p in directions:
                check_trace(page,r,p,data[r,p],steps[r,p])
            slider = page.locator('#sub')
            slider.press('Home')
            for n in range(8):
                if n:
                    slider.press('ArrowRight')
                cells = page.locator('#steps .grid').nth(3).locator('b').all_text_contents()
                assert len(cells)==3
                for p,cell in zip(directions,cells):
                    step = steps[r,p][n]
                    gap.near(number(cell),1000*(step['water_Ns']-weight*step['dt_s']),.000501)
            assert page.evaluate('frame')==before
            check_controls(page,r)
            for start in range(0,end+1,60):
                page.evaluate('start=>{for(let i=start;i<=Math.min(start+59,limit);++i) draw(i,radius)}',start)
        for row in page.locator('#history button').all():
            row.click()
            key = page.evaluate('radius')
            assert page.evaluate('frame===limit && view===0 && !relative && tab===0')
            cells = row.locator('b').all_text_contents()
            assert len(cells)==3
            for p,cell in zip(directions,cells):
                gap.near(number(cell),data[key,p][-1]['shift_mm'],.000501)
            page.screenshot(path=build/f'look-{key}.png',full_page=True)
        check_keys(page)
        check_layout(page)
        page.locator('#phase button').nth(1).click()
        assert page.evaluate('frame===0 && Number(el("speed").value)===0.1')
        page.locator('#play').click()
        page.wait_for_function('frame>from')
        page.locator('#play').click()
        assert page.evaluate('!playing')
        page.locator('#speed').select_option('2')
        page.locator('#play').click()
        page.wait_for_function('frame===back && !playing')
        assert not errors,errors
        print('5514 sections, 48 free-motion steps, 64 graph configurations, keyboard and mouse at 5 desktop sizes verified')
        browser.close()
