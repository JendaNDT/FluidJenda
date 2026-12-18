"""Compare three leg durations, then switch to underside pressure."""
from playwright.sync_api import sync_playwright
import shutil
import subprocess
from series import build
from web import render

scenes = [
    (150,0,False,'Každý blok se vychýlí o 2,5 mm a vrátí. Zelená kontrola zůstává na místě.'),
    (150,0,True,'Jedna cesta trvá 0,15 s. V tomto stavu se po pěti sekundách síly liší o 0,830 N.'),
    (300,0,True,'Při poloviční rychlosti vzrostl rozdíl sil na 1,209 N.'),
    (600,0,True,'Nejpomalejší pohyb zanechal v tomto stavu největší rozdíl sil, 1,487 N.'),
    (150,1,True,'Tlak pod blokem odvozujeme ze síly na celé spodní ploše 0,0225 m².'),
    (300,1,True,'Při délce jedné cesty 0,30 s se tlaky v posledních 100 ms liší o 47,14 Pa.'),
    (600,1,True,'Stejný trend jsme našli ve všech čtyřech stavech. Zpomalení rozdíl po návratu neodstranilo.'),
]


def generate():
    render()
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True,viewport=dict(width=1920,height=1080))
        page.set_content((build/'Tempo.html').read_text(encoding='utf-8'))
        page.evaluate("document.body.classList.add('film')")

        def view(scene):
            page.evaluate("""([duration,metric,detail,caption])=>{
              q=metric;
              choose(38,'down',duration,5000,detail,300+duration*.12);
              el('#caption').textContent=caption
            }""",scene)
            assert page.evaluate("el('#caption').getBoundingClientRect().bottom<=1060")

        view(scenes[3])
        page.screenshot(path=build/'Tempo.jpg',quality=96)
        command = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','8',
                   '-vcodec','mjpeg','-i','-','-vf','fps=30,format=yuv420p','-c:v','libx264',
                   '-threads','2','-preset','veryfast','-crf','18','-movflags','+faststart',
                   str(build/'Tempo.mp4')]
        with subprocess.Popen(command,stdin=subprocess.PIPE) as encoder:
            for scene in scenes:
                view(scene)
                back = scene[0]*12//100
                frames = ([back+1+round(i*299/47) for i in range(48)] if scene[2] else
                          [*range(1,19),*range(28,319,10)])
                for frame in frames:
                    page.evaluate('i=>step(i)',frame)
                    encoder.stdin.write(page.screenshot(type='jpeg',quality=94))
        browser.close()
        if encoder.returncode:
            raise RuntimeError('Video encoding failed')


if __name__=='__main__':
    generate()
