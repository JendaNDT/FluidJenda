"""Reproduce the native series. Keep the binary sections outside the repository."""
import argparse
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
field = repo / 'build/lean/field'
field.mkdir(exist_ok=True, parents=True)
parser = argparse.ArgumentParser()
parser.add_argument('--coarse', action='store_true', help='only 20 mm, for a quick local replay')
args = parser.parse_args()


def run(name, *params):
    module = name + ('.exe' if sys.platform == 'win32' else '')
    exe = next(p / module for p in (repo / 'build/core/Release', repo / 'build/core') if (p / module).is_file())
    subprocess.run([exe, *map(str, params)], check=True)


for n in ([50] if args.coarse else [50, 100]):
    for angle in [0, 15, 30, 45]:
        run('TiltRuns', field / f'wall-{n}-{angle}.csv', n, 480, angle, 'pressure', 'slice')
    run('TiltRuns', field / f'contact-{n}.csv', n, 480, 0, 'contact', 'slice')
run('TiltRuns', field / 'wall-50-240.csv', 50, 240, 0, 'pressure')
run('TiltRuns', field / 'settle-50-45.csv', 50, 480, 45, 'pressure', 'settle')
run('ImmersionParticles', field / 'legacy-50.csv', 50, 480)
