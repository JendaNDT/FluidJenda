"""Offline WASM, touch, controls, wave traces and full transfers in Chromium."""
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2]/'build/hybrid'
with sync_playwright() as pw:
    b = pw.chromium.launch(executable_path=shutil.which('chromium'))
    for width,height,layers in [(360,800,3),(390,844,5),(1280,860,7)]:
        p = b.new_page(viewport=dict(width=width,height=height),offline=True,has_touch=width<500)
        errors = []
        p.on('pageerror',lambda e: errors.append(str(e)))
        p.set_content((root/'Prenos.html').read_text(encoding='utf-8'))
        p.wait_for_function('typeof view!=="undefined"&&!!view',timeout=8000)
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth && view[15]===0')
        assert p.locator('#play').bounding_box()['y']+45<height
        p.locator('[data-n="7"]').click()
        p.locator('[data-t="75"]').click()
        p.locator('#where').select_option('2')
        p.locator('#angle').press('ArrowRight')
        assert p.evaluate('view[16]===.75 && view[18]===700 && id("goal").textContent==="76°"')
        p.locator('#play').click()
        p.wait_for_function('view[0]>.05')
        p.locator('#play').click()
        assert p.evaluate('!running && view[15]===700')
        p.locator('#reset').click()
        assert p.evaluate('!running && view[10]===0 && view[0]===0')
        p.locator('#where').select_option('1')
        p.locator(f'[data-n="{layers}"]').click()
        p.locator('[data-t="120"]').click()
        p.screenshot(path=str(root/f'initial-{width}.png'))
        if width==390:
            p.locator('#play').tap()
            p.wait_for_function('view[6]>90 && view[11]>0',timeout=45000)
            p.locator('#play').tap()
            assert p.evaluate('!running && view[6]>0')
            p.screenshot(path=str(root/'pour.png'))
            p.locator('#play').tap()
            p.wait_for_function('!running',timeout=45000)
            assert p.evaluate('view[0]>=4 && view[15]===0')
        else:
            p.evaluate('''() => {
                if(!sim.scoop())throw Error('scoop');
                for(let k=1;k<=80;k++){
                  if(sim.advance(120,30)!==k*30)throw Error('rejected');
                  paint();
                  if(Math.abs(view[4]+view[5]+view[6]+view[7]-14700)>1e-5)throw Error('volume');
                  if(k===40 && Math.round(view[5])!==100*layers)throw Error('lost during carry');
                }
            }''')
        assert p.evaluate('Math.round(view[4])===11200-layers*100 && Math.round(view[7])===3500+layers*100')
        assert p.evaluate('view[8]<1e-6 && view[9]<1e-10 && view[14]<0 && !id("message").textContent')
        p.locator('#b').click()
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert '61,4' in p.locator('#results').inner_text()
        p.screenshot(path=str(root/f'wave-{width}.png'))
        p.locator('#fine').select_option('20')
        p.locator('#mode').select_option('2')
        p.locator('#time').press('Home')
        assert '46,9' in p.locator('#results').inner_text()
        assert p.locator('#moment').inner_text()=='0,000 s'
        p.locator('#graph').click(position={'x':90,'y':40})
        assert p.evaluate('+id("time").value>0')
        p.locator('#a').click()
        p.locator('#reset').click()
        assert p.evaluate('view[15]===0 && view[0]===0')
        assert not errors,errors
        print('OK',width,'x',height,'full transfer',layers*100,'ml')
        p.close()
    p = b.new_page(offline=True)
    p.set_content((root/"Prenos.html").read_text(encoding="utf-8"))
    p.wait_for_function('typeof view!=="undefined"&&!!view')
    # Interrupt the pour, return toward upright, then pour out the rest.
    for layers in (3,5,7):
        for where in (0,1,2):
            end = p.evaluate('''([layers,where])=>{
                if(!sim.prepare(layers,where)||!sim.scoop())throw Error('scoop');
                for(let i=0;i<120;i++){
                    if(!sim.advance(i<60?90:i<75?0:120,30))throw Error('rejected');
                }
                paint();
                return Array.from(view);
            }''',[layers,where])
            assert round(end[4])==11200-100*layers and round(end[7])==3500+100*layers
            assert end[15]==0 and end[8]<1.e-6 and end[9]<1.e-10
    print('OK 9 interrupted pours')
    b.close()
