"""Portable preflight for a source checkout or either FluidJendaLab archive."""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'build/preflight'


def run(*args):
    print('+', *args, flush=True)
    subprocess.run(args, cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--measurements', action='store_true', help='audit the full archive without simulating again')
    parser.add_argument('--web', action='store_true', help='requires ziglang, playwright and Chromium')
    parser.add_argument('--benchmark', action='store_true', help='measure the CPU kernel on this machine')
    parser.add_argument('--profile-smoke', action='store_true', help='build the v60 tools and run short probes')
    parser.add_argument('--inventory', action='store_true', help='check the CI test manifest and write JUnit results')
    args = parser.parse_args()
    run('cmake', '-S', '.', '-B', OUT, '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_TESTING=ON',
        '-DPython3_EXECUTABLE='+sys.executable)
    build = ('cmake', '--build', OUT, '--config', 'Release', '--parallel', '2')
    run(*build)
    ctest = ['ctest', '--test-dir', OUT, '-C', 'Release']
    if args.inventory:
        info = subprocess.check_output([*ctest, '--show-only=json-v1'], cwd=ROOT, encoding='utf-8')
        names = sorted(t['name'] for t in json.loads(info)['tests'])
        (OUT/'tests.txt').write_text('\n'.join(names)+'\n', encoding='utf-8')
        expected = (ROOT/'Tests/CoreTests.txt').read_text(encoding='utf-8').splitlines()
        if names != expected or not names or len(set(names)) != len(names):
            parser.error(f'CTest inventory mismatch. Missing {set(expected)-set(names)}, '
                         f'new {set(names)-set(expected)}. Check build/preflight/tests.txt.')
        ctest += ['--output-junit', OUT/'results.xml', '--no-tests=error']
    run(*ctest, '--output-on-failure')
    if args.profile_smoke:
        def tool(name):
            run(*build, '--target', name)
            exe = name+'.exe' if sys.platform == 'win32' else name
            return next(path for path in (OUT/'Release'/exe, OUT/exe) if path.is_file())
        run(tool('RegionLifecycle'), '1')
        run(tool('SpillwayLab'), OUT/'spillway')
        run(tool('MixtureLab'), OUT/'mixtures', '--quick')
        run(tool('ThermalLab'), OUT/'thermal')
        run(tool('SoundLab'), OUT/'sound', '--ci')
        run(tool('CpuBaseline'), '--operations', OUT/'profile', '--quick')
    if args.measurements:
        for name, folder in (('Placement', 'vlna'), ('Uniform', 'vlna/uniform'),
                             ('Approach', 'pristup'), ('Fixed', 'pevny-krok')):
            raw = ROOT/'Mereni'/folder
            if not raw.is_dir():
                parser.error('Missing '+str(raw)+'. Use the full archive with --measurements.')
            run(sys.executable, f'Tests/Reference/Compare{name}.py', raw, '--out', OUT/'report', '--check')
    if args.web:
        run(sys.executable, 'Lab/build.py')
        run(sys.executable, 'Lab/check.py')
    if args.benchmark:
        run(*build, '--target', 'CpuBaseline')
        exe = 'CpuBaseline.exe' if sys.platform == 'win32' else 'CpuBaseline'
        run(next(path for path in (OUT/'Release'/exe, OUT/exe) if path.is_file()))


if __name__ == '__main__':
    main()
