"""Reconcile both controls, every contact bin and all stage/unit views offline."""
import shutil
from playwright.sync_api import sync_playwright


def number(text):
    return float(text.split()[0].replace('−','-').replace(',','.'))


def check_page(page,branches,cases,keys):
    data = page.evaluate('data')
    assert len(data)==80
    for name,(rows,maps) in zip(('on','off'),branches):
        for d,r in cases:
            for n,(g,i) in enumerate(keys):
                record = data[f'{name}-{r}-{g}-{d}-{i}']
                assert record['net']==rows[d,r][n]['water_Ns']*1000
                for f,face in zip(('bottom','top'),record['faces'],strict=True):
                    assert face['map']==[t[f+'_Ns']*1e6 for t in maps[d,r][225*n:225*(n+1)]]
    for d,r in cases:
        for n,(g,i) in enumerate(keys):
            for u in (0,1):
                tables,delta,graph,markers = page.evaluate("""args=>{
                  choose(...args);
                  const text=s=>all(s).map(e=>e.textContent);
                  return [all('article').map(a=>[...a.querySelectorAll('.net,td')].map(e=>e.textContent)),
                    text('.lower td'),text('.trackline b'),all('.marker').length]
                }""",[r,d,g,i,u])
                assert markers==2*g
                factor = 480 if u else 1000
                names = ('water_Ns','bottom_contact_Ns','top_contact_Ns','bottom_density_Ns',
                         'top_density_Ns','bottom_Ns','top_Ns')
                for j,(rows,_) in enumerate(branches):
                    assert tables[j][0].endswith(' N' if u else ' mN·s')
                    for text,key in zip(tables[j],names,strict=True):
                        assert abs(number(text)-rows[d,r][n][key]*factor)<.000501
                    assert abs(number(graph[j])-rows[d,r][4 if g else 9]['water_Ns']*factor)<.000501
                expected = [[rows[path,r][n]['water_Ns']*factor for rows,_ in branches]
                            for path in ('down','up')]
                expected.append([abs(a-b) for a,b in zip(*expected)])
                for text,value in zip(delta,[v for a,b in expected for v in (a,b,b-a)],strict=True):
                    assert abs(number(text)-value)<.000501


def check_player(path,validate,wall=False):
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.on('request',lambda e: errors.append(e.url))
        page.set_content(path.read_text(encoding='utf-8'))
        validate(page)
        for width,height in [(1024,768),(1280,720),(1366,768),(1440,900),(1920,1080)]:
            page.set_viewport_size(dict(width=width,height=height))
            if wall:
                page.click('#pairs')
                assert page.evaluate('!pairs && data===measurements["no-pairs"]')
                page.keyboard.press('p')
                assert page.evaluate('pairs && data===measurements.pairs')
            for key in ('r="38"','d="up"','g="1"','u="1"','i="4"'):
                page.click('[data-'+key+']')
            assert page.evaluate('r===38 && d==="up" && g===1 && i===4 && u===1')
            assert page.evaluate("""document.documentElement.scrollWidth===innerWidth &&
                el('.lower').getBoundingClientRect().bottom<=innerHeight &&
                all('button,td,th,.net').every(e=>e.scrollWidth<=e.clientWidth+1)""")
            for key in ('r','g','ArrowUp','ArrowLeft'):
                page.keyboard.press(key)
            page.click('[data-u="0"]')
            assert page.evaluate('r===48 && d==="down" && g===0 && i===3 && u===0')
            page.locator('canvas').first.hover()
            assert page.evaluate('pick.f===0 && pick.k===112 && el("#cell").textContent.includes("x 8, y 8")')
            page.locator('canvas').first.focus()
            page.keyboard.press('ArrowUp')
            assert page.evaluate('pick.k===127 && d==="down"')
            page.click('#play')
            page.wait_for_function('timer===null && i===4',timeout=8000)
            page.keyboard.press('Space')
            page.keyboard.press('Space')
            assert page.evaluate('timer===null && i===0')
        assert not errors,errors
        browser.close()
    print('Keyboard and mouse at 5 offline desktop sizes verified')


if __name__=='__main__':
    from series import archive, audit, build, cases, gravity
    check_player(build/'Dvojice.html',lambda page:check_page(page,audit(archive),cases,gravity.keys))
    print('36000 contact values and 80 views verified')
