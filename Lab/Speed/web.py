"""One desktop viewer for both measured forces and mean underside pressures."""
import json
from pathlib import Path
from series import archive, audit, area, build, tables, baseline


def render():
    data = audit(archive)
    traces = {f'{d}-{r}-{u}-{t}':[[row['water_N'],row['bottom_N']/area] for row in rows]
              for (d,r,u,t),rows in data.items()}
    offsets = {str(t):[row['gap_mm']-47.5 for row in rows]
               for (d,r,u,t),rows in data.items() if d=='down' and r==48 and u==2500}
    _,_,cases = next(tables(data))
    windows = {f'{d}-{round(r*10)}-{round(u*1000)}-{t}-{ms}':[f,p]
               for d,r,t,u,ms,f,_,p,*_ in cases}
    payload = dict(sets=traces,offsets=offsets,windows=windows,reference=baseline.target)
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    build.mkdir(parents=True,exist_ok=True)
    (build/'Tempo.html').write_text(template.replace('__DATA__',json.dumps(
        payload,allow_nan=False,separators=(',',':'))),encoding='utf-8')


if __name__=='__main__':
    render()
