"""Offline interactivity and comparison with all 2,404 measurements."""
import base64
import csv
import io
import shutil
from playwright.sync_api import sync_playwright
from series import audit, build, cases, duration, filename, gap, hold, hz, release, runs, seconds
from web import extra
from Lab.Hold.web import instant, averaged


def check_trace(page, d, r, source):
    rows = page.evaluate('k=>data[k].map(({section,...a})=>a)', d+str(r))
    assert len(rows) == duration*hz+1
    # Compare the raw positions too, without relying on the packing code.
    raw = (runs/(filename(d,r)+'.bin')).read_bytes().split(b'\xff\xff')
    assert raw[-1] == b'' and len(raw)==hold.release+len(rows)+1
    slices = page.evaluate('k=>data[k].map(v=>v.section)', d+str(r))
    for i, row in enumerate(rows):
        section = base64.b64decode(slices[i],validate=True)
        assert len(section)>0 and len(section)%4==0
        assert section == raw[hold.release+i]
        j = release(d)+i
        for key in instant+extra:
            gap.near(row[key], source[j][key])
        window = source[release(d)+1:j+1][-12:] if i else source[j-11:j+1]
        for key in averaged:
            gap.near(row[key], sum(a[key] for a in window)/len(window))
        gap.near(row['bottom_N']-row['top_N'],row['water_N'],2e-6)


def check_controls(page, r, data):
    page.locator('#radius button').nth(int(r==38)).tap()
    assert page.evaluate('radius') == r
    lookup = {(row['direction'], int(row['second'])): float(row['change_mm'])
              for row in csv.DictReader(io.StringIO(seconds(data))) if float(row['radius_mm'])==r/10}
    for sec in range(1,11):
        row = page.locator('#list button').nth(sec-1)
        for d,cell in zip(('down','up'), row.locator('b').all_text_contents()):
            value = float(cell.replace('−','-').replace(',','.').split()[0])
            gap.near(value,lookup[d,sec],.000501)
        row.tap()
        assert page.evaluate('frame')==hz*sec and row.get_attribute('aria-current')=='true'
    for mode in range(4):
        page.locator('nav button').nth(mode).tap()
        for lo in (0,120,480):
            page.locator('#span').select_option(str(lo))
            page.locator('#chart').tap()
            assert page.evaluate('([a,b])=>first===a && frame>a && frame<limit && tab===b',[lo,mode])
            assert page.evaluate('!/(NaN|undefined|Infinity)/.test(document.body.innerText)')
        page.locator('#end').tap()
        assert page.evaluate('frame===600')
        page.screenshot(path=build/f'look-{r}-{mode}.png',full_page=True)
        toggle = page.locator('#balance')
        assert toggle.is_visible() == (mode==2)
        if mode==2:
            toggle.tap()
            assert page.evaluate('balance && first===480 && frame===600')
            for lo in (0,120,480):
                page.locator('#span').select_option(str(lo))
                assert page.evaluate('''() => {
                  const [low,high]=domain(radius,4,first);
                  return low===-high && high>0 && pairAt(radius).every(rows=>
                    rows.slice(first).every(v=>Math.abs(reading(v,4))<high));
                }''')
            cells = page.locator('#metrics .pair').nth(1).locator('b').all_text_contents()
            assert len(cells)==2
            for d,cell in zip(('down','up'), cells):
                value,unit = cell.split()
                assert unit=='mN'
                mean = sum(row['water_N'] for row in data[d,r][-12:])/12
                gap.near(float(value.replace('−','-').replace(',','.')), (mean-gap.weight)*1000, .006)
            page.screenshot(path=build/f'look-{r}-net.png',full_page=True)
        for width in (320,360,844,1280,390):
            page.set_viewport_size(dict(width=width,height=844))
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'), (r,width,mode)
        if mode==2:
            toggle.tap()
            assert page.evaluate('!balance')
        page.locator('#jump').tap()
        assert page.evaluate('first===0 && frame===120')
        page.locator('#start').tap()
        assert page.evaluate('frame===0')
        page.locator('#scrub').press('End')
        assert page.evaluate('frame===600')
    page.locator('#speed').select_option('2')
    page.locator('#play').tap()
    page.wait_for_function('frame>from')
    page.locator('#play').tap()
    assert page.evaluate('!playing')
    for start in range(0,duration*hz+1,60):
        page.evaluate('a=>{for(let i=a;i<=Math.min(limit,a+59);i++)draw(i)}',start)


if __name__ == '__main__':
    data = audit(runs)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=390,height=844),offline=True,has_touch=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((build/'Klesani.html').read_text(encoding='utf-8'), timeout=60000)
        assert not errors, errors
        assert page.evaluate('frame===120 && first===0 && radius===48')
        for d, r in cases:
            check_trace(page,d,r,data[d,r])
        for r in gap.radii:
            check_controls(page,r,data)
        assert not errors, errors
        print('2404 sections and readings, 40 second intervals, 4 tabs and 3 time ranges checked offline')
        browser.close()
