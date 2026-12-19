"""Reproduce the v68 SurfaceLab matrix or collect the run diagnostics."""
import argparse
from pathlib import Path
import subprocess
import sys


def cases():
    for name in ('translate','rotate'):
        for n in (20,40,80):
            for hz in (500,1000):
                yield name,n,hz,1
                yield name,n,hz,60
    for n in (20,40,80):
        for hz in (2000,4000,8000):
            yield 'channel',n,hz,115
        for hz in (4000,8000):
            yield 'fall',n,hz,165
    for n in (20,40):
        yield 'jet',n,1000,35
    yield 'full',20,2000,115
    for mode,n in [('full',10),('pbf',10),('full',16),('pbf',20),('full',20)]:
        yield mode,n,1000,115
    for n,hz in [(20,500),(20,1000),(30,1000),(36,1000),(36,2000),(40,1000),(40,2000)]:
        yield 'marin',n,hz,200
    yield 'sensor',20,1000,200


def stem(mode, n, hz, count):
    label = f'{mode}-60' if count == 60 else mode
    return f'{label}-{n}-{hz}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory',type=Path)
    parser.add_argument('--exe',type=Path,help='Run the simulations first with this SurfaceLab executable')
    parser.add_argument('--archive',type=Path,help='Also evaluate the SPHERIC case 2 archive and export HTML')
    args=parser.parse_args()
    root=args.directory
    root.mkdir(exist_ok=True,parents=True)
    diagnostics=[]
    observed=[]
    for case in cases():
        name=stem(*case)
        command=list(map(str,case))
        data=root/f'{name}.csv'
        log=root/f'{name}.log'
        if args.exe:
            print('SurfaceLab',*command,flush=True)
            with data.open('wb') as out,log.open('wb') as err:
                subprocess.run([args.exe.resolve(),*command],stdout=out,stderr=err,check=True)
        if case[0]=='marin':
            observed.append(data)
        diagnostics.append(f'{data.name}   SurfaceLab {" ".join(command)}\n{log.read_text().strip()}\n')
    (root/'runs.txt').write_text('\n'.join(diagnostics),encoding='utf-8')
    checks=Path(__file__).resolve().parents[1]/'Tests'/'Reference'
    subprocess.run([sys.executable,checks/'SurfaceChecks.py','--synthetic',root],check=True)
    if args.archive:
        subprocess.run([sys.executable,checks/'SurfaceReport.py',args.archive,root/'marin.html',*observed],check=True)
        return subprocess.run([sys.executable,checks/'SurfaceChecks.py','--impact','--archive',args.archive,
                               *observed,root/'sensor-20-1000.csv']).returncode
    return 0


if __name__=='__main__':
    raise SystemExit(main())
