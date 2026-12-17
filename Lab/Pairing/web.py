"""Pack the matched v46 and v47 measurements for a self-contained offline page."""
import json
from pathlib import Path
from series import archive, audit, build, cases, gravity


def payload(branches):
    data = {}
    for branch,(rows,maps) in zip(('on','off'),branches):
        for d,r in cases:
            for n,(g,i) in enumerate(gravity.keys):
                record = rows[d,r][n]
                cells = maps[d,r][225*n:225*(n+1)]
                data[f'{branch}-{r}-{g}-{d}-{i}'] = {
                    'net':record['water_Ns']*1000,
                    'faces':[{
                        'contact':record[f+'_contact_Ns']*1000,
                        'density':record[f+'_density_Ns']*1000,
                        'total':record[f+'_Ns']*1000,
                        'map':[t[f+'_Ns']*1e6 for t in cells]
                    } for f in ('bottom','top')]
                }
    return data


if __name__=='__main__':
    data = payload(audit(archive))
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    build.mkdir(parents=True,exist_ok=True)
    (build/'Dvojice.html').write_text(template.replace('__DATA__',json.dumps(data,allow_nan=False,
                                                  separators=(',',':'))),encoding='utf-8')
