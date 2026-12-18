"""Recorded cuts at 1x or 4x, followed by the Cycles still."""
import subprocess
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':920},offline=True)
    p.set_content((root/'Smesi.html').read_text(encoding='utf-8'))
    p.add_style_tag(content='''#play,#start,#speed,nav button[aria-pressed=false]{display:none}
        .controls:before{content:"Čas simulace";color:#adc9d5}''')
    assert p.evaluate('document.body.scrollHeight<=innerHeight')
    enc=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','10','-vcodec','mjpeg',
                          '-i','-','-an','-vcodec','libx264','-threads','2','-preset','veryfast','-crf','17',
                          '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Smesi.mp4')],stdin=subprocess.PIPE)
    for case, stride in [(0,1), (3,1), (5,4), (6,4), (7,4)]:
        p.evaluate('i=>{mode(i<5?0:1);choose(i)}', case)
        p.evaluate("s=>document.querySelector('#start').parentElement.dataset.rate=s+'×'", stride)
        p.add_style_tag(content='.controls:before{content:attr(data-rate)}')
        for i in range(0, 601 if stride==4 else 81, stride):
            p.evaluate('i=>show(i)', i)
            enc.stdin.write(p.screenshot(type='jpeg', quality=95))
        p.evaluate('show(600)')
        enc.stdin.write(p.screenshot(type='jpeg', quality=95)*18)
    p.evaluate('mode(2)')
    enc.stdin.write(p.screenshot(type='jpeg', quality=95)*60)
    enc.stdin.close()
    assert enc.wait()==0
    browser.close()
