"""Reproduce the v68 SurfaceLab matrix or collect the run diagnostics."""
import argparse
from pathlib import Path
import subprocess
import sys


def cases(air_control=False):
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
    if air_control:
        for n in (30,36,40):
            yield 'vent',n,1000,200
        for n,hz in ((20,2000),(30,2000),(32,1000)):
            yield 'marin',n,hz,200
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
    parser.add_argument('--air-control',action='store_true',
                        help='Přidat tři odvětrané kontroly a tři běhy pro citlivost na síť a krok')
    parser.add_argument('--crest',action='store_true',
                        help='V pokusu MARIN zjemnit síť v rovině proudu podle rozměrů překážky')
    parser.add_argument('--spray',action='store_true',
                        help='V pokusu MARIN sledovat pád kapek a překryv proudu nad mezerou')
    parser.add_argument('--cut',action='store_true',help='Oříznout buňky podle přesné polohy kvádru MARIN')
    parser.add_argument('--deposit',action='store_true',help='Přenášet svislou hybnost řídkých kapek na dno')
    parser.add_argument('--plume',action='store_true',help='Zahrnout odpor dna a překážky v pokusu MARIN')
    parser.add_argument('--flight',action='store_true',help='Přenášet nerozlišený výstřik podle zaplnění buňky')
    parser.add_argument('--track',action='store_true',help='Zapsat řezy výstřikem a odezvy sond do protokolu')
    args=parser.parse_args()
    if (args.plume or args.flight) and not (args.deposit and args.cut):
        parser.error('Volby --plume a --flight vyžadují --cut a --deposit')
    if args.track and not args.cut:
        parser.error('Volba --track vyžaduje --cut')
    if (args.cut or args.deposit) and not args.spray:
        parser.error('Volby --cut a --deposit vyžadují --spray')
    root=args.directory
    root.mkdir(exist_ok=True,parents=True)
    diagnostics=[]
    observed=[]
    for case in cases(args.air_control):
        name=stem(*case)
        command=list(map(str,case))
        obstacle=case[0] in ('marin','vent','sensor')
        if args.crest and obstacle:
            command.append('--crest')
        if args.spray and obstacle:
            command.append('--spray')
            if args.cut:
                command.append('--cut')
            if args.deposit:
                command.append('--deposit')
            if args.plume:
                command.append('--plume')
            if args.flight:
                command.append('--flight')
            if args.track:
                command.append('--track')
        data=root/f'{name}.csv'
        log=root/f'{name}.log'
        if args.exe:
            print('SurfaceLab',*command,flush=True)
            with data.open('wb') as out,log.open('wb') as err:
                subprocess.run([args.exe.resolve(),*command],stdout=out,stderr=err,check=True)
        if case[0] in ('marin','vent'):
            observed.append(data)
        lines=log.read_text().splitlines()
        record='\n'.join(line for line in lines if not line.startswith('rez,')).strip()
        if obstacle:
            if ('spray=1' in record.split()) != args.spray:
                raise ValueError(f'Nesouhlasí režim rozptýlené vody v {log}')
            with data.open(encoding='utf-8-sig') as source:
                header=source.readline().strip().split(',')
            if ('drop7_Pa_s' in header)!=args.deposit or (args.deposit and (len(header)!=28 or header[-1]!='drop7_Pa_s')):
                raise ValueError(f'Nesouhlasí záznam dopadu kapek v {data}')
            fields=record.split()
            if ('plume=1' in fields)!=args.plume:
                raise ValueError(f'Nesouhlasí režim odporu stěn v {log}')
            if ('flight=1' in fields)!=args.flight:
                raise ValueError(f'Nesouhlasí režim letu v {log}')
            expected_rows=(case[3]*(10 if case[0]=='sensor' else 1)+1) if args.track else 0
            if sum(line.startswith('rez,') for line in lines)!=expected_rows:
                raise ValueError(f'Nesouhlasí počet řezů výstřikem v {log}')
            if ('cut=1' in fields)!=args.cut or ('deposit=1' in fields)!=args.deposit:
                raise ValueError(f'Nesouhlasí ořez nebo dopad kapek v {log}')
            if args.cut and not {'solid_m3=0.01024','crest_m=0.16','front_m=0.83'}.issubset(fields):
                raise ValueError(f'Nesouhlasí geometrie kvádru v {log}')
            n=case[1]
            longitudinal=max(n,32) if args.crest else n
            expected=f'cells_per_m={longitudinal},{n},{longitudinal}'
            if (args.crest or 'cells_per_m=' in record) and expected not in record.split():
                raise ValueError(f'Chybí nebo nesouhlasí rozlišení v {log}, očekávám {expected}')
        diagnostics.append(f'{data.name}   SurfaceLab {" ".join(command)}\n{record}\n')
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
