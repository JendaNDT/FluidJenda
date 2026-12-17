"""Shared player for paired one-step impulse and contact measurements."""
import json
from pathlib import Path



def payload(branches,cases,keys):
    data = {}
    for branch,(rows,maps) in zip(('on','off'),branches):
        for d,r in cases:
            for n,(g,i) in enumerate(keys):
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


def render(target,data,*,version,title,intro,subject,pairs=False):
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    toggle = '<button id="pairs" aria-pressed="true"></button>' if pairs else ''
    values = {'TITLE':title,'INTRO':intro,'SUBJECT':subject,'VERSION':str(version),
              'TOGGLE':toggle,'SHORTCUT':' &nbsp; · &nbsp; P odpuzování' if pairs else '',
              'DATA':json.dumps(data,allow_nan=False,separators=(',',':'))}
    for key,value in values.items():
        template = template.replace('__'+key+'__',value)
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(template,encoding='utf-8')
