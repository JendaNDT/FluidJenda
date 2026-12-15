"""Portable preflight for a source checkout or either FluidJendaLab archive."""
import argparse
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
    args = parser.parse_args()
    run('cmake', '-S', '.', '-B', OUT, '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_TESTING=ON',
        '-DPython3_EXECUTABLE='+sys.executable)
    build = ('cmake', '--build', OUT, '--config', 'Release', '--parallel', '2')
    run(*build)
    run('ctest', '--test-dir', OUT, '-C', 'Release', '--output-on-failure')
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
