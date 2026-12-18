"""Render both recorded resolutions in slow motion. No interpolation of physics."""
import subprocess
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':920},offline=True)
    p.set_content((root/'Prepad.html').read_text(encoding='utf-8'))
    p.add_style_tag(content='''#play,#start,#speed,nav button[aria-pressed=false]{display:none}
        .controls:before{content:"Zpomalení 0,5×";color:#adc9d5}''')
    assert p.evaluate('document.body.scrollHeight<=innerHeight')
    enc=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','15','-vcodec','mjpeg',
                          '-i','-','-an','-vcodec','libx264','-threads','2','-preset','veryfast','-crf','17',
                          '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Prepad.mp4')],stdin=subprocess.PIPE)
    for mode in [0,1]:
        p.evaluate('m=>choose(m)',mode)
        for i in range(181):
            p.evaluate('i=>show(i)',i)
            enc.stdin.write(p.screenshot(type='jpeg',quality=95))
    enc.stdin.close()
    assert enc.wait()==0
    browser.close()
