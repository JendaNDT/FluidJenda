"""Encode portrait videos directly from the measured player frames."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright


def hold_frames():
    for radius in (48, 38):
        for direction in ('down', 'up'):
            for i in range(240,421):
                still = f'scene-{direction}-{radius}-{i}' if i in (300,420) else None
                yield [i,radius,direction], {300:25,420:36}.get(i,1), still


def movie(build, name, paint, frames=hold_frames):
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=432, height=800), offline=True)
        page.set_content((build/f'{name}.html').read_text(encoding='utf-8'), timeout=60000)
        cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
               '-codec:v', 'libx264', '-threads', '2', '-preset', 'veryfast', '-crf', '18',
               '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/f'{name}.mp4')]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
            for args, count, still in frames():
                img = base64.b64decode(page.evaluate(paint, args))
                if still:
                    (build/f'{still}.jpg').write_bytes(img)
                for _ in range(count):
                    encoder.stdin.write(img)
            final = base64.b64decode(page.evaluate(paint, [-1,0,'']))
            (build/f'{name}.jpg').write_bytes(final)
            for _ in range(180):
                encoder.stdin.write(final)
            encoder.stdin.close()
            if encoder.wait():
                raise SystemExit('ffmpeg failed')
        browser.close()
