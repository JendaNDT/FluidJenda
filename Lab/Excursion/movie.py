"""Film the paired controls with a slow outbound and return leg."""
from playwright.sync_api import sync_playwright
import shutil
import subprocess
from series import build
from web import render

scenes = [
    (38,'down',2500,False,'Každá křivka začíná stejnou vodou. Zelená ukazuje sílu na blok bez pohybu.'),
    (38,'down',500,True,'Po návratu z 0,5 mm se síly v posledních 100 ms liší o 0,025 N.'),
    (38,'down',1000,True,'Při vychýlení o 1 mm je v tomto pokusu rozdíl 0,030 N.'),
    (38,'down',2500,True,'Při 2,5 mm se rozdíl zvětšil na 0,830 N. Blok je přitom v obou kopiích stejně hluboko.'),
    (38,'up',2500,True,'Po původním příjezdu zdola se stejný pohyb projevil slaběji. Rozdíl činí 0,364 N.'),
    (48,'down',2500,True,'Při odstupu 4,8 mm a původním příjezdu shora se síly liší o 0,645 N.'),
    (48,'up',2500,True,'Při 2,5 mm vychází ve čtyřech stavech průměrný rozdíl mezi opačnými pohyby 0,565 N.'),
]


def generate():
    render()
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
        page = browser.new_page(offline=True,viewport=dict(width=1920,height=1080))
        page.set_content((build/'Vychyleni.html').read_text(encoding='utf-8'))
        page.evaluate("document.body.classList.add('film')")

        def view(scene):
            page.evaluate("""([radius,dir,amp,detail,caption])=>{
              choose(radius,dir,amp,5000,detail,318);
              el('#caption').textContent=caption
            }""",scene)
            assert page.evaluate("el('#caption').getBoundingClientRect().bottom<=1060")

        view(scenes[3])
        page.screenshot(path=build/'Vychyleni.jpg',quality=96)
        command = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','8',
                   '-vcodec','mjpeg','-i','-','-vf','fps=30,format=yuv420p','-c:v','libx264',
                   '-threads','2','-preset','veryfast','-crf','18','-movflags','+faststart',
                   str(build/'Vychyleni.mp4')]
        with subprocess.Popen(command,stdin=subprocess.PIPE) as encoder:
            for scene in scenes:
                view(scene)
                frames = ([19+round(i*299/47) for i in range(48)] if scene[3] else
                          [*range(1,19),*range(28,319,10)])
                for frame in frames:
                    page.evaluate('i=>step(i)',frame)
                    encoder.stdin.write(page.screenshot(type='jpeg',quality=94))
        browser.close()
        if encoder.returncode:
            raise RuntimeError('Video encoding failed')


if __name__=='__main__':
    generate()
