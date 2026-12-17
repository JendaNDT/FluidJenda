"""Generate one offline file with all measured frame forces and window means."""
from pathlib import Path
import json
from series import archive, audit, build, tables, target


def render():
    data = audit(archive)
    sets = {f'{d}-{r}-{u}':[row['water_N'] for row in rows] for (d,r,u),rows in data.items()}
    offsets = {str(u):[round(row['gap_mm']-47.5,8) for row in rows]
               for (d,r,u),rows in data.items() if d=='down' and r==48}
    _,columns,cases = next(tables(data))
    windows = {f'{d}-{int(r*10)}-{int(u*1000)}-{ms}':force
               for d,r,u,ms,force,*_ in cases}
    payload = dict(sets=sets,offsets=offsets,windows=windows,reference=target)
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    build.mkdir(parents=True,exist_ok=True)
    (build/'Vychyleni.html').write_text(template.replace('__DATA__',json.dumps(
        payload,allow_nan=False,separators=(',',':'))),encoding='utf-8')


if __name__=='__main__':
    render()
