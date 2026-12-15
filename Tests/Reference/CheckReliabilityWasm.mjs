// Optional cross-check of the full sweep with the web build's compiler and
// floating-point target. The WASI command can only see its output directory.
import { execFileSync } from 'node:child_process';
import { mkdir, readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { WASI } from 'node:wasi';

const root = fileURLToPath(new URL('../../', import.meta.url));
const python = process.env.PYTHON || 'python3';
const core = 'Plugins/FluidJenda/Source/FluidJendaCore';
const output = 'build/reliability-wasm';
const run = args => execFileSync(python, args, { cwd: root, stdio: 'inherit' });
await mkdir(root+output, { recursive: true });
run(['-m', 'ziglang', 'c++', '-target', 'wasm32-wasi', '-std=c++17', '-O3', '-s',
     '-fno-exceptions', '-fno-rtti', '-DFLUIDJENDACORE_API=', '-I', core+'/Public', '-I', 'Lab', '-I', 'Source/FluidJendaLab/Public',
     'Tests/Reference/ReliabilityRuns.cpp', 'Source/FluidJendaLab/Private/Valley.cpp', core+'/Private/Flow.cpp',
     '-o', output+'/check.wasm']);
const wasi = new WASI({ version: 'preview1', args: ['ReliabilityRuns', '/out/journeys.csv'],
                       preopens: { '/out': root+output } });
const module = await WebAssembly.compile(await readFile(root+output+'/check.wasm'));
const instance = await WebAssembly.instantiate(module, wasi.getImportObject());
if (wasi.start(instance) !== 0) throw new Error('WebAssembly drive sweep failed');
run(['Tests/Reference/CompareReliability.py', output+'/journeys.csv', '--out', output+'/report', '--check']);
