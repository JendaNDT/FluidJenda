"""Render six scans, then hold the comparison of the last 50 ms."""
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build, ticks
from web import render

scenes = [
    (48,'down','Blok přijel shora. Po zastavení vody měníme příspěvek stěn z 50 % na 40 nebo 60 %.'),
    (48,'up','Při příjezdu zdola se síla při 50 % drží zhruba 3 N pod klidovým vztlakem.'),
    (48,'diff','Porovnáváme oba příjezdy ve stejném okamžiku. Nula by znamenala stejnou sílu.'),
    (38,'down','Při menším odstupu a příjezdu shora se při 50 % síla drží těsně nad klidovým vztlakem.'),
    (38,'up','Po příjezdu zdola zůstává síla při 50 % téměř stálá, ale schází jí zhruba 3,5 N.'),
    (38,'diff','Ani při menším odstupu nezmizel vliv směru příjezdu. Při 50 % je rozdíl téměř 4 N.'),
]


def generate():
    render()
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True,viewport=dict(width=1920,height=1080))
        page.set_content((build/'Kalibrace.html').read_text(encoding='utf-8'))
        page.evaluate("document.body.classList.add('film')")

        def view(radius,direction,window,caption):
            page.evaluate("""([radius,dir,windowIndex,caption])=>{
              choose(radius,dir,windowIndex,47);
              el('#caption').textContent=caption
            }""",[radius,direction,window,caption])
            assert page.evaluate("el('#caption').getBoundingClientRect().bottom<=1060")

        view(38,'up',0,'Při 50 % je odchylka nejmenší. Všechny výchozí stavy ale vznikly právě při 50 %.')
        page.screenshot(path=build/'Kalibrace.jpg',quality=96)
        command = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','8',
                   '-vcodec','mjpeg','-i','-','-vf','fps=30,format=yuv420p','-c:v','libx264',
                   '-threads','2','-preset','veryfast','-crf','16','-movflags','+faststart',
                   str(build/'Kalibrace.mp4')]
        with subprocess.Popen(command,stdin=subprocess.PIPE) as encoder:
            for radius,direction,caption in scenes:
                view(radius,direction,0,caption)
                for j in range(ticks):
                    page.evaluate('i=>step(i)',j)
                    encoder.stdin.write(page.screenshot(type='jpeg',quality=94))
            view(38,'up',2,'Při 60 % je průměr za posledních 50 ms blízko cíli. Síla přitom stále výrazně kolísá.')
            still = page.screenshot(type='jpeg',quality=94)
            for _ in range(ticks):
                encoder.stdin.write(still)
        browser.close()
        if encoder.returncode:
            raise RuntimeError('Video encoding failed')


if __name__=='__main__':
    generate()
