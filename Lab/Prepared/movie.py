"""Render six scans, then hold the full comparison with a magnified view."""
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build, calibration
from web import render

ticks = calibration.ticks
scenes = [
    (48,'down','Vlevo vznikly všechny výchozí stavy při 50 %. Vpravo má každá křivka vlastní přípravu.'),
    (48,'up','Při 50 % se nic nepřepíná. Zelená kontrolní křivka je v obou grafech stejná.'),
    (48,'diff','Porovnáváme dvě různé dráhy. Ve stejné hloubce by měl být klidový vztlak stejný.'),
    (38,'down','Při 60 % kleslo kolísání síly v tomto pokusu ze 4,432 na 0,002 N.'),
    (38,'up','Při příjezdu zdola se síla na blok stále drží pod klidovým vztlakem.'),
    (38,'diff','Nula by znamenala shodu obou příjezdů. Rozdíl přetrvává i po odstranění přepnutí.'),
]


def generate():
    render()
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True,viewport=dict(width=1920,height=1080))
        page.set_content((build/'Priprava.html').read_text(encoding='utf-8'))
        page.evaluate("document.body.classList.add('film')")

        def view(radius,direction,window,caption):
            page.evaluate("""([radius,dir,windowIndex,caption])=>{
              choose(radius,dir,windowIndex,47);
              el('#caption').textContent=caption
            }""",[radius,direction,window,caption])
            assert page.evaluate("el('#caption').getBoundingClientRect().bottom<=1060")

        view(38,'up',0,'Se stálým nastavením síla téměř nekolísá. Po příjezdu zdola však zůstává pod klidovým vztlakem.')
        page.screenshot(path=build/'Priprava.jpg',quality=96)
        command = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','8',
                   '-vcodec','mjpeg','-i','-','-vf','fps=30,format=yuv420p','-c:v','libx264',
                   '-threads','2','-preset','veryfast','-crf','16','-movflags','+faststart',
                   str(build/'Priprava.mp4')]
        with subprocess.Popen(command,stdin=subprocess.PIPE) as encoder:
            for radius,direction,caption in scenes:
                view(radius,direction,0,caption)
                for j in range(ticks):
                    page.evaluate('i=>step(i)',j)
                    encoder.stdin.write(page.screenshot(type='jpeg',quality=94))
            page.evaluate('zoom=true')
            view(38,'up',0,'Vpravo je zvětšená stupnice. Za celých 100 ms má 60 % jen o 0,009 N menší průměrnou odchylku než 50 %.')
            still = page.screenshot(type='jpeg',quality=94)
            for _ in range(ticks):
                encoder.stdin.write(still)
        browser.close()
        if encoder.returncode:
            raise RuntimeError('Video encoding failed')


if __name__=='__main__':
    generate()
