"""Film the default experiment at 2/3 speed, including the 3D return to the tank."""
from pathlib import Path
import shutil
import subprocess
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2] / 'build/dip'
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport={'width': 390, 'height': 564}, device_scale_factor=2, offline=True)
    p.set_content((root / 'Ponor.html').read_text(encoding='utf-8'))
    p.wait_for_function('typeof now!=="undefined"&&!!now')
    p.add_style_tag(content="""
        .settings,#buttons,#status,#position,#pour,details{display:none}
        main{margin:14px auto 0;padding-bottom:0}body{padding:0} header{margin-bottom:20px}
        #top{padding:14px 14px 3px}
        .metric{padding:12px}#balance{padding:12px}
        #track{height:6px;border-radius:4px;background:#224350;margin:15px 0 8px;overflow:hidden}
        #track div{height:100%;background:var(--a)}
        footer{color:var(--quiet);font-size:14px;display:flex;justify-content:space-between}
        footer b{color:#d4e5e9;font-weight:550}
    """)
    p.evaluate('''() => {
        id('balance').parentNode.insertAdjacentHTML('afterend',
          '<div id="track"><div id="elapsed"></div></div><footer><b>Celkem 20,48 l</b><span>1,5× zpomaleno</span></footer>');
    }''')
    assert p.evaluate('document.documentElement.scrollHeight<=innerHeight')
    cmd = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '20',
           '-i', '-', '-vf', 'tpad=start_mode=clone:start=8:stop_mode=clone:stop=20',
           '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-threads', '2', '-movflags', '+faststart', str(root / 'Ponor.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        for i in range(0, 451, 2):
            volumes = p.evaluate('''i=>{
              if(i<=270)show(i);
              else {
                if(i===272 && !pour())throw Error('Rejected transfer');
                stepPour();stepPour();
              }
              id('elapsed').style.width=i/4.5+'%';
              return [now[2],now[3],now[13]]
            }''', i)
            assert abs(sum(volumes)-20480) < 1.e-6
            frame = p.screenshot(type='png')
            if i == 108:
                (root / 'Ponor.png').write_bytes(frame)
            proc.stdin.write(frame)
        assert abs(volumes[1]-20480) < 1.e-6
    assert proc.returncode == 0
    browser.close()
