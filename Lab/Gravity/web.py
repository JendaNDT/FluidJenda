"""Pack only measured values into an offline desktop page."""
import json
from pathlib import Path
from series import archive, audit, build, cases, keys


def render(rows, cells, target):
    data = {}
    for d,r in cases:
        for index,(g,i) in enumerate(keys):
            row = rows[d,r][index]
            tiles = cells[d,r][225*index:225*(index+1)]
            data[f'{d}-{r}-{g}-{i}'] = {
                'net':row['water_Ns']*1000,
                'faces':[{
                    'contact':row[face+'_contact_Ns']*1000,
                    'density':row[face+'_density_Ns']*1000,
                    'total':row[face+'_Ns']*1000,
                    'map':[t[face+'_Ns']*1e6 for t in tiles]
                } for face in ('bottom','top')]
            }
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(html.replace('__MEASUREMENTS__',json.dumps(data,allow_nan=False,separators=(',',':'))),
                      encoding='utf-8')
    print(target,target.stat().st_size)


if __name__=='__main__':
    render(*audit(archive),build/'Gravitace.html')
