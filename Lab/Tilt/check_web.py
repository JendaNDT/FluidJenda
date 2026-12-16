"""Check the packed replay against its source CSVs and exercise touch controls."""
from pathlib import Path
import csv
import shutil
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2] / 'build/lean'
with (root / 'summary.csv').open() as f:
    summary = {r['run']: r for r in csv.DictReader(f) if r['hz'] == '480'}
errors = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport={'width': 390, 'height': 850}, has_touch=True, offline=True)
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((root / 'Naklon.html').read_text(encoding='utf-8'), timeout=60000)
    p.wait_for_function('typeof active!=="undefined"&&!!active')
    assert set(p.evaluate('Object.keys(series)')) == set(summary)
    for tag, row in summary.items():
        p.locator('#resolution').select_option(str(1000 // int(row['spacing_mm'])))
        if tag.startswith('contact-'):
            p.locator('#mode').select_option('contact')
        else:
            p.locator(f'[data-angle="{row["angle_deg"]}"]').tap()
        p.locator('#end').tap()
        assert p.evaluate('key()') == tag
        values = p.evaluate('active.points[frame]')
        assert values[3:5] == [int(row['inside_ml']), int(row['above_rim_ml'])]
        assert abs(float(row['static_limit_ml'])-p.evaluate('limit(angle)')) < .001
        assert p.evaluate('frame===135 && !playing && id("delta").innerText.startsWith("Rozdíl")')
        with (root / 'field' / (tag+'.csv')).open() as f:
            points = list(csv.DictReader(f))[::2]
        frames = p.evaluate('''() => active.points.map((v,i)=>{
            const bytes=atob(active.frames[i]);
            if(!bytes.length || bytes.length%5!==0)throw Error('Missing particle data');
            return v.slice(3,5)
        })''')
        assert len(frames) == len(points) == 136
        assert frames == [[int(r['inside_ml']), int(r['above_rim_ml'])] for r in points]
    for width in [320, 360, 390, 820, 1280]:
        p.set_viewport_size({'width': width, 'height': 840})
        p.locator('[data-angle="45"]').tap()
        assert p.evaluate('angle===45 && mode==="wall" && frame===135')
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert p.evaluate('id("scene").clientHeight>220 && id("chart").width>200')
        p.locator('#chart').tap()
        assert p.evaluate('frame>40 && frame<90 && !playing')
        i = p.evaluate('frame')
        p.locator('#mode').select_option('contact')
        assert p.evaluate('angle===0 && mode==="contact" && frame') == i
        p.locator('#time').press('Home')
        assert p.evaluate('frame===0 && active.points[0][3]===0')
        p.locator('#play').tap()
        p.wait_for_function('frame>1 && playing')
        p.locator('#play').tap()
        assert p.evaluate('frame>0 && !playing')
        p.locator('#time').press('End')
    p.locator('[data-angle="30"]').tap()
    p.locator('#play').tap()
    p.wait_for_function('playing && frame>0 && frame<135')
    p.wait_for_function('!playing && frame===135', timeout=20000)
    p.locator('summary').tap()
    assert p.locator('#audit').is_visible()
    assert not errors, errors
    print(len(summary), 'captures, all frames match, playback and controls OK')
    browser.close()
