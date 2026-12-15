"""Film the half-litre, 120 degree WASM run with the actual state every ten ticks."""
from pathlib import Path
import shutil
import subprocess
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2]/'build/hybrid'
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport={'width':390,'height':552},device_scale_factor=2,offline=True)
    p.set_content((root/'Prenos.html').read_text(encoding='utf-8'))
    p.wait_for_function('typeof view!=="undefined"&&!!view')
    p.add_style_tag(content="""
        nav,details,#carry .controls{display:none}
        main{margin:18px auto 0} header{margin-bottom:20px}
        .figurehead{padding:14px 14px 3px}
        .ledger{padding:14px 12px}.balance{padding:13px 12px}
        #portions{display:flex;height:8px;overflow:hidden;border-radius:4px;margin:17px 0 8px}
        footer{color:var(--dim);font-size:14px;display:flex;justify-content:space-between}
        footer b{color:var(--text);font-weight:550}
    """)
    p.evaluate('''() => {
        id('carry').insertAdjacentHTML('beforeend',
          '<div id="portions"></div><footer><b>Přenos 500 ml</b><span>2,5× zpomaleno</span></footer>');
        for(const color of ['#73e5be','#ffcb84','#77c7fd']){
            const bar=document.createElement('i');
            bar.style.background=color;
            id('portions').appendChild(bar);
        }
    }''')
    assert p.evaluate('document.documentElement.scrollHeight<=innerHeight')
    cmd = ['ffmpeg','-loglevel','error','-y','-f','image2pipe','-framerate','24',
           '-i','-','-vf','tpad=start_mode=clone:start=12:stop_mode=clone:stop=25',
           '-c:v','libx264','-preset','veryfast','-crf','16','-pix_fmt','yuv420p',
           '-threads','2','-movflags','+faststart',str(root/'Prenos.mp4')]
    with subprocess.Popen(cmd,stdin=subprocess.PIPE) as proc:
        for i in range(241):
            amounts = p.evaluate('''i=>{
              if(i===1 && !sim.scoop())throw Error('Rejected scoop');
              if(i && sim.advance(120,10)!==i*10)throw Error('Rejected step');
              paint();
              const shares=[view[5],view[6],view[7]-3500];
              shares.forEach((v,j)=>id('portions').children[j].style.width=Math.max(0,v/5)+'%');
              return Array.from(view.slice(4,8)).map(Math.round)
            }''',i)
            assert sum(amounts)==14700
            frame = p.screenshot(type='png')
            if i==198:
                (root/'Prenos.png').write_bytes(frame)
            proc.stdin.write(frame)
        assert amounts==[10700,0,0,4000]
    assert proc.returncode==0
    browser.close()
