"""Offline checks for a standalone Odtok.html against the archived measurements."""
import csv
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright
from series import archive, build, cases

fields = ('time_s', 'angle_deg', 'inside_ml', 'transit_ml', 'basin_ml', 'limit_ml',
          'water_Nm', 'free', 'omega_rad_s', 'water_N', 'drive_Nm')
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport=dict(width=390, height=844), offline=True, has_touch=True)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((build/'Odtok.html').read_text(encoding='utf-8'), timeout=60000)
    p.wait_for_function('!!engine')
    runs = p.evaluate("""()=>Object.fromEntries(Object.entries(series).map(([name,s])=>{
        if(s.frames.length!==s.points.length||s.frames.some(f=>atob(f).length%5))
           throw Error('Bad capture '+name);
        return [name,s.points]
    }))""")
    assert set(runs) == {tag for tag, *_, render in cases() if render}
    for tag, points in runs.items():
        with (archive/(tag+'.csv')).open() as f:
            rows = list(csv.DictReader(f))[::2]
        assert points == [[round(float(row[k]), 6) for k in fields] for row in rows], tag
    print(len(runs), 'captures,', sum(map(len, runs.values())), 'frames matched')
    assert p.evaluate("frame===108 && !playing && fill===1100")
    p.tap('#play')
    p.wait_for_function('frame>110 && playing')
    p.tap('#play')
    assert p.evaluate('!playing')
    p.locator('#time').press('End')
    for amount in (0, 600, 1100):
        p.tap(f'[data-ml="{amount}"]')
        assert p.evaluate("n=>frame===210 && current===series['free-'+n]", amount)
    p.tap('#chart', position=dict(x=40, y=12))
    assert p.evaluate('frame<10')
    p.tap('[data-tab="rim"]')
    p.tap('#reset')
    for model in ('flush', 'sphere', 'fine', 'fine-sphere', 'pressure'):
        p.select_option('#model', model)
        tag = model if model.startswith('fine') else model+'-45'
        assert p.evaluate("key=>frame===150 && current===series[key] && "
                          "id('amount').textContent===ml(current.points[150][2])", tag)
    for angle in (30, 60, 45):
        p.tap(f'[data-deg="{angle}"]')
        assert p.evaluate("n=>current===series['flush-'+n]", angle)
    for width in (320, 360, 390, 1280):
        p.set_viewport_size(dict(width=width, height=844))
        for tab in ('swing', 'rim', 'live'):
            p.tap(f'[data-tab="{tab}"]')
            assert p.evaluate("document.documentElement.scrollWidth <= innerWidth && "
                              "['scene','chart','play'].every(k=>id(k).clientWidth>100)"), (width, tab)
    p.set_viewport_size(dict(width=360, height=800))
    p.tap('[data-ml="600"]')
    p.locator('#target').press('End')
    p.wait_for_function('live[1]>60 && !free')
    p.tap('#play')
    p.wait_for_function('live[7]===1 && live[1]<40')
    assert p.evaluate('live[10]===0 && live[2]+live[3]+live[4]===600')
    p.tap('#play')
    p.wait_for_function('live[7]===0')
    p.tap('#reset')
    assert p.evaluate('!playing && !free && live[0]===0 && live[2]===600')
    p.tap('[data-ml="1100"]')
    p.locator('#target').press('Home')
    p.wait_for_function('live[1]<-60 && live[4]>0')
    assert p.evaluate('live[2]+live[3]+live[4]===1100 && !failed')
    p.tap('[data-tab="swing"]')
    assert p.evaluate('!playing && frame===108')
    browser.close()
    assert not errors, errors
    print('Offline controls, layout, capture, release, recapture and live outflow OK')
