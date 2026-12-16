"""Verify every replay against the archived 3D measurements without network."""
from playwright.sync_api import sync_playwright
from series import archive, build, check
import shutil

data, _ = check(archive)
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=360, height=800), has_touch=True, offline=True)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((build/'Plovani.html').read_text(encoding='utf-8'), timeout=60000)
    rows = p.evaluate("""()=>Object.fromEntries(Object.entries(data).map(([k,r])=>{
        if(r.values.length!==r.frames.length||r.frames.some(f=>!f.length||atob(f).length%5))
            throw Error(k);
        return [k,r.values]
    }))""")
    assert set(rows) == set(data)
    for tag, values in rows.items():
        fields = ['time_s', 'angle_deg'] + (['centre_mm', 'force_N', 'torque_Nm'] if tag.startswith('float')
                                           else ['inside_ml', 'transit_ml', 'basin_ml'])
        assert values == [[round(row[k], 6) for k in fields] for row in data[tag][::2]], tag
    p.tap('#play')
    p.wait_for_function('frame>2 && playing')
    p.tap('#speed')
    assert p.evaluate('playing && rate===.5')
    p.tap('#play')
    assert p.evaluate('!playing')
    p.tap('#end')
    for grams in (750, 450, 950):
        p.tap(f'[data-mass="{grams}"]')
        assert p.evaluate("m=>frame===90 && current===data['float-'+m+'-12']", grams)
    for option in ('-12', '0', '12-half', '12-scaled', '12'):
        p.select_option('#fall', option)
        assert p.evaluate("o=>mass===750 && current===data['float-750-'+o]", option)
    p.tap('#chart', position=dict(x=45, y=18))
    assert p.evaluate("frame<4")
    p.tap('[data-mode="pour"]')
    p.locator('#time').press('End')
    for duration in (1, 6, 3):
        p.tap(f'[data-turn="{duration}"]')
        for mode in ('pour-10', 'pour-5', 'scaled-10'):
            p.select_option('#pitch', mode)
            assert p.evaluate("key=>frame===30*(turn+2) && current===data[key]", mode+'-'+str(duration))
    for w in (320, 360, 390, 1280):
        p.set_viewport_size(dict(width=w, height=800))
        for mode in ('float', 'pour'):
            p.tap(f'[data-mode="{mode}"]')
            assert p.evaluate('document.documentElement.scrollWidth<=innerWidth && frame===0'), (mode, w)
    browser.close()
    assert not errors, errors
    print(len(rows), 'offline captures,', sum(map(len, rows.values())), 'frames matched. Controls OK.')
