"""One self-contained desktop viewer for both films and the light A/B pair."""
import base64
from pathlib import Path
import sys

root = Path(sys.argv[1])
html = Path(__file__).with_name('gallery.html.in').read_text(encoding='utf-8')
for file in ['Kapky.mp4','Prelevani.mp4','Bez-kaustiky.png','S-kaustikou.png','stills/3-2.png','stills/4-42.png']:
    mime = 'video/mp4' if file.endswith('.mp4') else 'image/png'
    uri = 'data:'+mime+';base64,'+base64.b64encode((root/file).read_bytes()).decode('ascii')
    html = html.replace('{{'+file+'}}',uri)
(root/'Makro.html').write_text(html,encoding='utf-8')
