"""Capture seven real-time experiments with the matching stereo recording."""
import subprocess
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

root=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,executable_path=sys.argv[2] if len(sys.argv)>2 else None,
        args=['--disable-gpu','--disable-dev-shm-usage','--disable-background-networking'])
    p=browser.new_page(viewport={'width':1366,'height':920},offline=True)
    p.set_content((root/'Zvuk.html').read_text(encoding='utf-8'))
    p.add_style_tag(content='.transport,#seek,footer{display:none}')
    assert p.evaluate('document.body.scrollHeight<=innerHeight')
    enc=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','15','-vcodec','mjpeg',
                          '-i','-','-i',str(root/'Zvuk.wav'),'-map','0:v','-map','1:a','-c:a','aac','-b:a','192k',
                          '-c:v','libx264','-threads','2','-preset','veryfast','-crf','17',
                          '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Zvuk.mp4')],stdin=subprocess.PIPE)
    with enc.stdin:
        for i in range(840):
            p.evaluate('i=>show(Math.floor(i/120),(i%120)/15)',i)
            enc.stdin.write(p.screenshot(type='jpeg', quality=95))
    assert enc.wait()==0
    browser.close()
