"""Film two synchronous sections of the native PBF captures, offline."""
import base64
from pathlib import Path
import shutil
import subprocess
import sys
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2] / 'build/lean'
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport={'width': 390, 'height': 820}, device_scale_factor=2, offline=True)
    p.set_content((root / 'Naklon.html').read_text(encoding='utf-8'), timeout=60000)
    p.wait_for_function('typeof active!=="undefined"&&!!active')
    p.add_style_tag(content='#scene{width:374px;height:258px;aspect-ratio:auto}')
    p.evaluate('''() => {
      const out=document.createElement('canvas'),c=out.getContext('2d');
      out.width=864;out.height=1536;c.scale(2,2);
      const ink='#eef8ff',faint='#a9c5d0',aqua='#7fecc4',gold='#ffca7e';
      function label(text,x,y,size,weight,color,right=false){
        c.font=weight+' '+size+'px system-ui';c.fillStyle=color;
        c.textAlign=right?'right':'left';c.fillText(text,x,y)
      }
      window.film=(i)=>{
        frame=i;
        c.fillStyle='#071821';c.fillRect(0,0,432,768);
        label('F L U I D J E N D A   /   2 5',21,26,12,700,aqua);
        label(fmt(i/30,2)+' s',411,27,15,600,faint,true);
        label('Nabírání pod úhlem',20,61,30,680,ink);
        for(const target of [0,45]){
          const y=target?408:78;
          active=series['wall-'+n+'-'+target];
          const v=active.points[i];
          scene(v);
          const shade=c.createLinearGradient(0,y,0,y+318);
          shade.addColorStop(0,'#133444');shade.addColorStop(1,'#0e2634');
          c.fillStyle=shade;c.beginPath();c.roundRect(16,y,400,318,17);c.fill();
          c.strokeStyle='#2d505e';c.lineWidth=1;c.stroke();
          label(target?'Náklon 45°':'Svisle',30,y+25,16,650,ink);
          label('Mez v klidu '+ml(limit(v[2])),401,y+25,14,500,faint,true);
          c.drawImage(id('scene'),29,y+27,374,258);
          label('V nádobě',30,y+304,14,500,faint);
          label(ml(v[3]),103,y+304,17,670,aqua);
          label('Nad otvorem',227,y+304,14,500,faint);
          label(ml(v[4]),401,y+304,17,670,gold,true);
        }
        label('Řez 3D simulací  •  '+(1000/n)+' mm',19,752,14,500,faint);
        label('2× zpomaleno',412,752,14,500,faint,true);
        return out.toDataURL('image/png').split(',')[1]
      }
    }''')
    if '--still' in sys.argv:
        (root / 'still.png').write_bytes(base64.b64decode(p.evaluate('film(98)')))
    else:
        cmd = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '15',
               '-i', '-', '-vf', 'tpad=start_mode=clone:start=5:stop_mode=clone:stop=27',
               '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
               '-threads', '2', '-movflags', '+faststart', str(root / 'Naklon.mp4')]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
            for i in range(136):
                frame = base64.b64decode(p.evaluate('i=>film(i)', i))
                if i == 98:
                    (root / 'Naklon.png').write_bytes(frame)
                proc.stdin.write(frame)
        assert proc.returncode == 0
    browser.close()
