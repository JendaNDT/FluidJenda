"""Optional playback checks. Requires Playwright, Chromium and ffprobe."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
from playwright.sync_api import sync_playwright

root = Path(sys.argv[1]).resolve()
probe = subprocess.check_output(['ffprobe','-loglevel','error','-select_streams','v:0',
                                '-show_streams','-of','json',str(root/'Potok.mp4')])
stream = json.loads(probe)['streams'][0]
assert (stream['width'],stream['height'])==(1088,1656)
assert stream['codec_name']=='h264' and int(stream['nb_frames'])==196
assert stream['r_frame_rate']=='24/1' and stream['pix_fmt']=='yuv420p'

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    for width,height in [(360,800),(390,844),(1280,860)]:
        page = browser.new_page(viewport={'width':width,'height':height},
                                has_touch=width<500,offline=True)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.set_content((root/'Potok.html').read_text(encoding='utf-8'))
        has_pbf = page.locator('#method').is_visible()
        if has_pbf:
            assert page.locator('#a').inner_text()=='16,1 cm'
            assert page.evaluate('id("imA").src===frames.PBF[17]')
            page.locator('#method').select_option('FJ')
        assert page.locator('#a').inner_text()=='17,0 cm'
        assert page.evaluate('id("imA").src===frames.FJ[17]')
        assert page.locator('#b').inner_text()=='18,3 cm'
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
        if width<500:
            page.locator('#next').tap()
        else:
            page.locator('#next').click()
        assert '19 / 49' in page.locator('#frame').inner_text()
        page.locator('#prev').click()
        page.locator('#where').select_option('side')
        assert page.locator('#a').inner_text()=='29,3 cm'
        assert page.locator('#b').inner_text()=='35,1 cm'
        if has_pbf:
            page.locator('#method').select_option('PBF')
            assert page.locator('#a').inner_text()=='29,2 cm'
        page.locator('#scrub').press('Home')
        assert '1 / 49' in page.locator('#frame').inner_text()
        page.locator('#speed').select_option('24')
        page.locator('#play').click()
        page.wait_for_function('document.querySelector("#scrub").value>2')
        page.locator('#play').click()
        assert page.locator('#play').inner_text()=='Přehrát'
        page.locator('#scrub').press('End')
        assert '49 / 49' in page.locator('#frame').inner_text()
        page.locator('#chart').click(position={'x':32,'y':45})
        assert '1 / 49' in page.locator('#frame').inner_text()
        page.locator('#where').select_option('staff')
        page.evaluate('go(17)')
        page.screenshot(path=str(root/f'check-{width}.png'),full_page=True)
        if width==390:
            page.evaluate('''async () => {
                for (const uri of [...Object.values(frames).flat()]) {
                    const image = new Image(); image.src=uri; await image.decode();
                    if(image.naturalWidth!==544||image.naturalHeight!==340)throw Error('image dimensions');
                }
            }''')
        assert not errors,errors
        print('OK',width,'x',height)
        page.close()
    browser.close()
