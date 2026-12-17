"""Reconcile the desktop page with the measured components and the 15x15 bins."""
from math import isclose
import shutil
from playwright.sync_api import sync_playwright
from series import archive, audit, build, cases, keys


def test_data(page,rows,tiles):
    data = page.evaluate('data')
    assert len(data)==40
    for d,r in cases:
        for index,(g,i) in enumerate(keys):
            record = data[f'{d}-{r}-{g}-{i}']
            row = rows[d,r][index]
            assert record['net']==row['water_Ns']*1000
            for field,face in zip(('bottom','top'),record['faces'],strict=True):
                for suffix,key in (('_contact','contact'),('_density','density'),('','total')):
                    assert face[key]==row[field+suffix+'_Ns']*1000
                expected = tiles[d,r][index*225:(index+1)*225]
                assert face['map']==[t[field+'_Ns']*1e6 for t in expected]


def test_views(page,rows):
    for radius in (38,48):
        for direction in ('down','up','diff'):
            for stage in range(5):
                for unit in (0,1):
                    result = page.evaluate("""([r,d,i,v])=>{
                        u=v; choose(r,d,i);
                        return all('article').map(a=>[a.querySelector('b').textContent,
                          ...[...a.querySelectorAll('td')].map(e=>e.textContent)])
                    }""",[radius,direction,stage,unit])
                    for j,strings in enumerate(result):
                        index = stage+5*j
                        def value(field):
                            def raw(d):
                                return rows[d,radius][index][field]
                            v = raw('up')-raw('down') if direction=='diff' else raw(direction)
                            return v*(480 if unit else 1000)
                        names = ['water_Ns','bottom_contact_Ns','top_contact_Ns',
                                 'bottom_density_Ns','top_density_Ns','bottom_Ns','top_Ns']
                        assert strings[0].endswith(' N' if unit else ' mN·s')
                        for field,text in zip(names,strings,strict=True):
                            n = float(text.split()[0].replace('−','-').replace(',','.'))
                            assert isclose(n,value(field),abs_tol=.000501), (field,n,value(field))


def main():
    rows,tiles = audit(archive)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.on('request',lambda request: errors.append(request.url))
        page.set_content((build/'Gravitace.html').read_text(encoding='utf-8'))
        test_data(page,rows,tiles)
        test_views(page,rows)
        for width,height in [(1024,768),(1280,720),(1366,768),(1440,900),(1920,1080)]:
            page.set_viewport_size(dict(width=width,height=height))
            page.click('[data-u="0"]')
            page.click('[data-d="up"]')
            page.click('[data-r="38"]')
            page.click('[data-i="4"]')
            assert page.evaluate('r===38 && d==="up" && u===0 && i===4')
            for k in ('r','ArrowUp','ArrowLeft'):
                page.keyboard.press(k)
            assert page.evaluate('r===48 && d==="down" && i===3')
            page.keyboard.press('d')
            assert page.evaluate('d==="diff"')
            page.click('[data-u="1"]')
            assert page.evaluate("""document.documentElement.scrollWidth===innerWidth &&
                all('button,td,.net,.summary,th').every(b=>b.scrollWidth<=b.clientWidth+1)""")
            page.locator('canvas').first.hover()
            assert page.evaluate('selection.k===112 && selection.f===0 && el("#pick").textContent.includes("x 8, y 8")')
            page.locator('canvas').first.focus()
            page.keyboard.press('ArrowUp')
            assert page.evaluate('selection.k===127 && i===3')
            page.click('#play')
            page.wait_for_function('timer===null && i===4',timeout=8000)
            page.keyboard.press('Space')
            page.keyboard.press('Space')
            assert page.evaluate('timer===null && i===0')
        assert not errors,errors
        browser.close()
    print('18000 map values, 120 tables and 5 offline desktop sizes verified')


if __name__=='__main__':
    main()
