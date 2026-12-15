"""Record the actual WASM jug states at the same ticks as the full-pour C++ test."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import shutil
import subprocess

root = Path(__file__).resolve().parents[2]/'build/pbf'
with sync_playwright() as pw:
    b = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = b.new_page(viewport={'width':390,'height':556},device_scale_factor=2,offline=True)
    p.set_content((root/'Prelevani.html').read_text(encoding='utf-8'))
    p.wait_for_function('typeof view!=="undefined" && !!view')
    p.add_style_tag(content="""
        .meter ~ *,details{display:none}
        #status{font-size:13px;font-weight:600;letter-spacing:.03em}
        .meter{margin-bottom:14px}
        main{margin:18px auto 0}
        .top{font-size:11px}
        article:after{content:'1 částice = 1 ml   ·   3× zpomaleno';display:block;
           color:#aac0c8;font-size:14px;text-align:center}
    """)
    assert p.evaluate('document.documentElement.scrollHeight<=innerHeight')
    cmd = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','20',
           '-i','-','-vf','tpad=start_mode=clone:start=8:stop_mode=clone:stop=19',
           '-c:v','libx264','-preset','veryfast','-crf','16','-pix_fmt','yuv420p',
           '-threads','2','-movflags','+faststart',str(root/'Prelevani.mp4')]
    with subprocess.Popen(cmd,stdin=subprocess.PIPE) as proc:
        for i in range(205):
            data = p.evaluate('''i=>{
              const target=i>12 && i<=114 ? 120:0;
              if(i && sim.jugStep(target,10)!==i*10)throw Error('Rejected step');
              update();
              id('status').textContent=i<=12?'Klidná hladina':i<=114?
                (view[1]<120?'Náklon nádoby':'Přelití do nádrže'):view[1]>.01?'Návrat nádoby':'Celý litr je dole';
              return Array.from(view.slice(2,6))
            }''',i)
            assert sum(data[:3])==1000 and data[3]==1
            proc.stdin.write(p.screenshot(type='png'))
        assert data[:3]==[0,0,1000],data
    assert proc.returncode==0
    b.close()
