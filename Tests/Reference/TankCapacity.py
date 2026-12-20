"""Měření opakovaných kroků nádrže. Upravuje výhradně dočasné kopie dvou souborů."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VOLUME = ROOT / 'Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume'


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError(f'Zdroj se změnil, zkontroluj místo měření u {old!r}.')
    return text.replace(old, new)


def instrument(transport, pressure):
    # V původním režimu po vyčerpání limitu jen zjistíme, kdy by se smyčka
    # zastavila. Výsledek stále odmítneme a do světa jej nikdy nepředáme.
    transport = replace_once(transport, 'bool changed=false;', '''
        bool changed=false;
        double excess=0;
        std::size_t where=0, count=0;''')
    transport = replace_once(transport, 'const double factor=room/incoming;', '''
                if (incoming-room>excess) { excess=incoming-room; where=i; }
                ++count;
                const double factor=room/incoming;''')
    transport = replace_once(transport, 'if (!changed) break;', '')
    transport = replace_once(transport, 'if (pass+1>=limit)', r'''
        if (changed && pass+1==limit)
            std::fprintf(stderr,"L,%zu,%.12g,%zu,%zu,%zu,%.12g\n",count,excess,
                where%c.nx,where/c.nx%c.ny,where/c.nx/c.ny,grid.cells[where].alpha);
        if (!changed || pass+1>=4*limit)
            std::fprintf(stderr,"P,%d,%d\n",pass+1,int(changed));
        if (!changed && (pass<limit || EXTENDED)) break;
        if (!changed || pass+1>=4*limit)''')
    pressure = replace_once(pressure,
        'if (auto result=PressureProjection(*grid).run(current->time,ends,inputs); !result) return result;',
        r'''const auto result=PressureProjection(*grid).run(current->time,ends,inputs);
        std::fprintf(stderr,"T,%.9g,%zu,%zu,%zu,%.9g,%s\n",ends.back(),ends.size(),
            grid->stats.steps,grid->stats.iterations,grid->stats.peakSpeed,result.reason);
        if (!result) return result;''')
    return '#include <cstdio>\n' + transport, '#include <cstdio>\n' + pressure


def prepare(directory, timing):
    transport = (VOLUME / 'Advection.cpp').read_text(encoding='utf-8')
    pressure = (VOLUME / 'Projection.cpp').read_text(encoding='utf-8')
    if timing:
        transport = replace_once(transport, 'if (pass+1>=limit)',
                                 'if (pass+1>=(EXTENDED ? 4*limit : limit))')
    else:
        transport, pressure = instrument(transport, pressure)
    for name, source in [('Advection', transport), ('Projection', pressure)]:
        (directory / f'{name}.cpp').write_text(source, encoding='utf-8')

    (directory / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(TankCapacity LANGUAGES CXX)
if(NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(core "${root}/Plugins/FluidJenda/Source/FluidJendaCore")
set(v "${core}/Private/Volume")
foreach(mode IN ITEMS original extended)
    add_executable(${mode} "${root}/Lab/Volume3D/TankComparison.cpp" Projection.cpp Advection.cpp
        "${v}/MacGrid.cpp" "${v}/DomainWorld.cpp" "${v}/VolumeStep.cpp")
    target_include_directories(${mode} PRIVATE "${root}/Source/FluidJendaLab/Public" "${core}/Public" "${v}")
    target_compile_features(${mode} PRIVATE cxx_std_17)
    target_compile_definitions(${mode} PRIVATE FLUIDJENDACORE_API= EXTENDED=$<STREQUAL:${mode},extended>)
    set_target_properties(${mode} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}")
endforeach()
''', encoding='utf-8')


def trials(log, limit, extended):
    counts, over = [], []
    reasons = {'': 'prijato', 'corrected velocity step limit': 'rychlost',
               'capacity iteration limit': 'kapacita'}
    for kind, *row in csv.reader(log.splitlines()):
        if kind == 'L':
            over = row
        elif kind == 'P':
            if row[1] != '0':
                raise ValueError('Ani čtyřnásobek limitu nestačil.')
            counts.append(int(row[0]))
        elif kind == 'T':
            time, plan, done, iters, speed, reason = row
            status = reasons[reason]
            if len(counts) != int(done):
                raise ValueError('Neshoda počtu podkroků a přenosů.')
            refused = status == 'kapacita'
            if refused and (extended or not over or counts[-1] <= limit):
                raise ValueError('Chybí údaje o vyčerpání limitu.')
            used = counts[:-1] + [limit] if refused else counts
            yield [limit*(4 if extended else 1), time, plan, done, status, iters, speed,
                   sum(used), max(used, default=0), *([counts[-1]] + over if refused else ['']*7)]
            counts, over = [], []
        else:
            raise ValueError(f'Neznámý řádek měření {kind}.')


def run(build, mode, target, scale, step, frames):
    exe = build / mode
    if exe.with_suffix('.exe').is_file():
        exe = exe.with_suffix('.exe')
    with target.open('wb') as stream:
        process = subprocess.run([exe, str(scale), step, str(frames)],
                                 stdout=stream, stderr=subprocess.PIPE)
    if process.returncode:
        raise RuntimeError(process.stderr[-300:].decode(errors='replace'))
    return process.stderr.decode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='nová složka pro výsledky')
    parser.add_argument('--scale', type=int, default=2, choices=[2, 3], help='násobek rozlišení hry')
    parser.add_argument('--frames', type=int, default=100, choices=range(1, 101), metavar='1–100',
                        help='počet intervalů po 10 ms')
    parser.add_argument('--mode', choices=['original', 'extended', 'both'], default='both',
                        help='původní limit, čtyřnásobný limit nebo oba')
    parser.add_argument('--step-ms', choices=['1.25', '2.5', '5'], help='horní mez podkroku v ms')
    parser.add_argument('--timing', action='store_true',
                        help='měřit čas bez výpisu pokusů, zopakovat v opačném pořadí')
    args = parser.parse_args()
    modes = ('original', 'extended') if args.mode == 'both' else (args.mode,)
    step = args.step_ms or ('5' if args.scale == 2 else '2.5')
    args.output.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory(dir=args.output.resolve()) as tmp:
        path = Path(tmp)
        prepare(path, args.timing)
        build = path / 'build'
        subprocess.run(['cmake', '-S', tmp, '-B', build, f'-Droot={ROOT.as_posix()}'], check=True)
        subprocess.run(['cmake', '--build', build, '--config', 'Release', '--target', *modes], check=True)
        if args.timing:
            for index, mode in enumerate(modes + modes[::-1], 1):
                run(build, mode, args.output / f'{index}-{mode}.csv', args.scale, step, args.frames)
            return
        with (args.output / 'pokusy.csv').open('w', newline='', encoding='utf-8') as out:
            writer = csv.writer(out, lineterminator='\n')
            writer.writerow('limit,cas_s,plan,dokoncene_projekce,stav,iterace_tlaku,'
                            'mez_rychlosti_m_s,pruchody_celkem,nejvice_pruchodu,dobeh_do,'
                            'zmenene_bunky,nejvetsi_prebytek,i,j,k,podil_vody'.split(','))
            for mode in modes:
                log = run(build, mode, args.output / f'{mode}.csv', args.scale, step, args.frames)
                writer.writerows(trials(log, 40*args.scale, mode == 'extended'))


if __name__ == '__main__':
    main()
