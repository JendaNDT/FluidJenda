"""Generate the self-contained desktop comparison."""
import json
from pathlib import Path
from series import archive, audit, build, calibration


def measurements(data):
    _,columns,summary = list(calibration.tables(data))[-1]
    return dict(traces={f'{d}-{r}-{p}':y for (d,r,p),y in data.items()},
                summary=[dict(zip(columns.split(),row)) for row in summary])


def render():
    sets = [measurements(calibration.audit(calibration.archive)),measurements(audit(archive))]
    template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    data = json.dumps(dict(sets=sets,reference=calibration.target),allow_nan=False,separators=(',',':'))
    build.mkdir(parents=True,exist_ok=True)
    (build/'Priprava.html').write_text(template.replace('__DATA__',data),encoding='utf-8')


if __name__=='__main__':
    render()
