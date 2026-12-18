"""Recorded cuts at 5x, followed by the Cycles still."""
import subprocess
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':920},offline=True)
    p.set_content((root/'Teplo.html').read_text(encoding='utf-8'))
    p.add_style_tag(content='''#play,#start,#speed,#reference,nav button[aria-pressed=false]{display:none}
        .controls:before{content:"Čas 5×";color:#adc9d5}''')
    assert p.evaluate('document.body.scrollHeight<=innerHeight')
    enc=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','10','-vcodec','mjpeg',
                          '-i','-','-an','-vcodec','libx264','-threads','2','-preset','veryfast','-crf','17',
                          '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Teplo.mp4')],stdin=subprocess.PIPE)
    for case in ['equal','winter','melt','closed','open','boil']:
        p.evaluate('mode=>select(mode)', case)
        for i in range(0,601,5):
            p.evaluate('i=>show(i)', i)
            enc.stdin.write(p.screenshot(type='jpeg', quality=95))
        enc.stdin.write(p.screenshot(type='jpeg', quality=95)*14)
    p.evaluate('document.querySelector("#reference").click()')
    enc.stdin.write(p.screenshot(type='jpeg', quality=95)*60)
    enc.stdin.close()
    assert enc.wait()==0
    browser.close()
