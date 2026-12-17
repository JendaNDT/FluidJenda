"""Generate one offline file from the audited 100 ms trajectories."""
import json
from pathlib import Path
from series import archive, audit, build, tables, target


def render():
    data = audit(archive)
    series = {f'{d}-{r}-{p}':values for (d,r,p),values in data.items()}
    _,columns,summary = next(t for t in tables(data) if t[0]=='summary')
    measurements = dict(traces=series,reference=target,
                        summary=[dict(zip(columns.split(),row)) for row in summary])
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    build.mkdir(parents=True,exist_ok=True)
    (build/'Kalibrace.html').write_text(template.replace('__DATA__',json.dumps(
        measurements,allow_nan=False,separators=(',',':'))),encoding='utf-8')


if __name__=='__main__':
    render()
