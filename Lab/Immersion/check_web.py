"""Offline smoke tests for the shipped controls, the WASM matrix and a full pour."""
import csv
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2]
with (root / 'docs/protokoly/ponor/runs.csv').open() as f:
    reference = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport={'width': 390, 'height': 844}, has_touch=True, offline=True)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((root / 'build/dip/Ponor.html').read_text(encoding='utf-8'))
    p.wait_for_function('typeof now!=="undefined"&&!!now')
    results = p.evaluate('''() => {
        let cases=0, maxError=0, data=[];
        for(let mm=-30;mm<=50;mm+=5)
        for(const travel of [8,14,24])
        for(const dwell of [2,6,12])
        for(const release of [0,1]){
            const n=sim.prepare(mm,travel,dwell,release);
            if(!n)throw Error([mm,travel,dwell,release]+' failed');
            const a=new Float64Array(sim.memory.buffer,sim.rows(),n*32);
            let prev=0;
            for(let i=0;i<n;i++){
                const v=a.subarray(i*32,i*32+32);
                if(!v.every(Number.isFinite) || v[2]<prev-1e-8 || v[2]>1300+1e-8 ||
                   v[4]<0 || (v[9] && v[5]!==0))throw Error([mm,travel,dwell,release,i]+' state');
                maxError=Math.max(maxError,v[15],Math.abs(v[2]+v[3]-20480));
                prev=v[2];
            }
            const last=a.subarray(-32);
            if(last[9]!==release)throw Error('Release mismatch');
            data.push([mm,travel,dwell,release,last[2],last[4],last[5],last[1]]);
            cases++;
        }
        setup();
        return {cases,maxError,data}
    }''')
    assert results['cases'] == 306 and results['maxError'] < 1.e-6
    lookup = {tuple(row[:4]): row[4:] for row in results['data']}
    for row in reference:
        key = (round(1000*row['low_rim_m'])-200, round(10*row['travel_s']),
               round(10*row['dwell_s']), row['released'])
        for got, name in zip(lookup[key], ['load_ml', 'final_buoyancy_N', 'final_grip_N', 'final_rim_m']):
            assert abs(got-row[name]) < 1.e-6, (key, got, row[name])
    print('306 trajectories, 14 native comparisons, max volume error (ml)', results['maxError'])
    for width in [360, 1280, 390]:
        p.set_viewport_size({'width': width, 'height': 844})
        p.locator('#height').press('End')
        p.locator('#position').press('End')
        assert p.evaluate('now[2]===0 && id("pour").hidden && now[5]>0')
        p.locator('#height').press('Home')
        p.locator('#travel').select_option('8')
        p.locator('#dwell').select_option('12')
        p.locator('#position').press('End')
        assert p.evaluate('Math.abs(now[2]-1300)<1e-7 && !id("pour").hidden')
        p.locator('#free').tap()
        p.locator('#position').press('End')
        assert p.evaluate('now[9]===1 && now[5]===0 && Math.abs(now[4]-now[10])<.05')
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
        p.locator('#plot').tap()
        assert p.evaluate('index>0 && index<frames.length-1 && !running')
        p.locator('#up').tap()
        p.locator('#reset').tap()
        p.locator('#play').tap()
        p.wait_for_function('running && index>1')
        p.locator('#play').tap()
        assert p.evaluate('!running && index>0')
    p.reload()
    p.set_content((root / 'build/dip/Ponor.html').read_text(encoding='utf-8'))
    p.wait_for_function('typeof now!=="undefined"&&!!now')
    p.locator('#position').press('End')
    p.locator('#pour').tap()
    p.wait_for_function('progress===180 || !!id("status").textContent', timeout=60000)
    assert p.evaluate('progress===180 && Math.abs(now[12]-972.13213124)<1e-6 && now[14]===0')
    assert p.evaluate('now[15]<1e-6 && Math.abs(now[3]-20480)<1e-6 && !running')
    p.locator('#play').tap()
    assert p.evaluate('!returning && !running && now[0]===0 && !id("position").disabled')
    assert not errors, errors
    browser.close()
    print('Controls, offline playback and 3D return OK')
