"""Build the self-contained preview with Python 3 and ziglang==0.14.1."""
import base64
import csv
import json
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
root = lab.parent
host = root / 'Source/FluidJendaLab'
core = root / 'Plugins/FluidJenda/Source/FluidJendaCore'


def comparison_data():
    """Use the same recorded measurements in the offline and hosted views."""
    groups = {}
    for name in ('ValleyRuns', 'ValleyGrids', 'ValleyTimings', 'ValleyRoutes'):
        path = root / 'Tests/Reference' / (name + '.csv')
        with path.open(encoding='utf-8', newline='') as source:
            for row in csv.DictReader(source):
                sample = groups.setdefault(row['case'], {}).setdefault(float(row['dx_m']), {})
                if name == 'ValleyRoutes':
                    sample[row['route']] = [float(t) for t in row['transitions_s'].split('|') if t]
                elif name == 'ValleyRuns':
                    sample.update(B=100*float(row['Bmax_m']), C=100*float(row['Cmax_m']),
                                  volume=float(row['crossed_m3']))
                elif name == 'ValleyGrids':
                    sample.update(peak=float(row['Qpeak_m3_s']), area=float(row['wet_max_m2']))
                else:
                    sample['seconds'] = float(row['median_s'])
    data = {case: [groups[case][dx] for dx in (1, .5, .25)] for case in ('closed', 'pulse20', 'breach')}
    for samples in data.values():
        for sample in samples:
            if sample.keys() != {'B', 'C', 'volume', 'peak', 'area', 'seconds', 'B20', 'C20', 'B30', 'C30'}:
                raise ValueError('Missing or inconsistent valley measurements')
    return json.dumps(data, allow_nan=False, separators=(',', ':'))


def ford_data():
    reference = root / 'Tests/Reference'
    with (reference / 'FordSummary.csv').open(encoding='utf-8', newline='') as source:
        samples = {float(row['dx_m']): row for row in csv.DictReader(source) if row['domain'] == 'local'}
    with (reference / 'BedSummary.csv').open(encoding='utf-8', newline='') as source:
        bed = {(row['domain'], float(row['dx_m'])): row for row in csv.DictReader(source)}

    def trace_file(name):
        with (reference / name).open(encoding='utf-8', newline='') as source:
            rows = list(csv.DictReader(source))
        if [int(row['tick']) for row in rows] != list(range(601)):
            raise ValueError(f'Missing measurements in {name}')
        return rows

    def series(sample, rows, key):
        depths = [round(100*float(row[key]), 5) for row in rows]
        events = {limit: [round(10*float(sample[f'{action}{limit}_s']))
                          for action in ('close', 'below', 'open')] for limit in (20, 30)}
        grid = dict(cm=100*float(sample['dx_m']), depths=depths, events=events)
        if 'time_s' in sample:
            grid['seconds'] = float(sample['time_s'])
        return grid

    trace, controls = trace_file('FordTrace.csv'), trace_file('BedTrace.csv')
    grids = [series(samples[dx], trace, f'B_{int(1000*dx)}mm_m') for dx in (.5, .25, .125)]
    parent = series(bed['parent', .125], controls, 'parent_m')
    fixed = [series(bed['fixed', .25], controls, 'fixed250_m'),
             series(bed['parent_fixed', .125], controls, 'parent_fixed_m'),
             series(bed['fixed', .125], controls, 'fixed125_m')]
    rates = [float(row['Q_m3_s']) for row in trace[1:201]]
    return json.dumps(dict(grids=grids, parent=parent, fixed=fixed, rates=rates),
                      allow_nan=False, separators=(',', ':'))


def drive_data():
    # Keep the phone data compact. Display rounding never decides a journey.
    data = {limit: {name: [] for name in ('coarse', 'parent', 'fine')} for limit in (20, 30)}
    with (root/'Tests/Reference/DriveTrace.csv').open(encoding='utf-8', newline='') as source:
        for r in csv.DictReader(source):
            series = data[int(r['limit_cm'])][r['grid']]
            if int(r['start_tick']) != len(series):
                raise ValueError('Missing or duplicate departure')
            depths = [round(10000*float(r['at_'+wheel+'_m'])) for wheel in ('fl', 'fr', 'rl', 'rr')]
            series.append([int(r['closed']), int(r['stopped']), round(1000*float(r['peak_s'])),
                           int(r['wheel']), *depths])
    if not all(len(rows) == 601 for grids in data.values() for rows in grids.values()):
        raise ValueError('Incomplete drive series')
    return json.dumps({k:list(v.values()) for k,v in data.items()}, separators=(',', ':'))


def reliability_data():
    # Keep the original three-mesh measurement independent from the new run.
    # Do not infer pass/fail from rounded depths shown on a phone.
    reference = root/'Tests/Reference'
    scenarios = ('closed', 'pulse20', 'breach')
    limits = (20, 30)
    original = {(case, limit): [] for case in scenarios for limit in limits}
    with (reference/'ReliabilityWindows.csv').open(encoding='utf-8', newline='') as source:
        for row in csv.DictReader(source):
            trips = original[row['case'], int(row['limit_cm'])]
            start, end = int(row['first_tick']), int(row['last_tick'])
            if start != len(trips) or not start <= end <= 600:
                raise ValueError('Gap or overlap in full-valley departures')
            pairs = [[int(row[f'{road}_stop_{size}']) for road in 'BC'] for size in (100, 50, 25)]
            if any(flag not in (0, 1) for pair in pairs for flag in pair):
                raise ValueError('Invalid drive outcome')
            trips.extend([pairs]*(end-start+1))
    if not all(len(rows) == 601 for rows in original.values()):
        raise ValueError('Missing full-valley departures')

    windows = {case: {limit: [] for limit in limits} for case in scenarios}
    depths = {case: {limit: [] for limit in limits} for case in scenarios}
    with (reference/'RefinementTrace.csv').open(encoding='utf-8', newline='') as source:
        for row in csv.DictReader(source):
            case, limit, t = row['case'], int(row['limit_cm']), int(row['start_tick'])
            peaks, periods = depths[case][limit], windows[case][limit]
            if t != len(peaks) or t > 600:
                raise ValueError('Missing or duplicate fine departure')
            pairs = original[case, limit][t] + [[int(row[r+'_stop_125']) for r in 'BC']]
            values = [float(row[f'{r}_peak_{size}_m']) for size in (250, 125) for r in 'BC']
            for h, stop in zip(values, pairs[2]+pairs[3]):
                if not 0 <= h < 100 or stop != int(h >= limit/100):
                    raise ValueError('Invalid depth or inconsistent drive outcome')
            peaks.append([round(h*100000) for h in values])  # thousandths of a centimetre
            if periods and periods[-1][1] == pairs:
                periods[-1][0] = t
            else:
                periods.append([t, pairs])
    if not all(len(rows) == 601 for profiles in depths.values() for rows in profiles.values()):
        raise ValueError('Missing fine measurements')
    costs = {case: {} for case in scenarios}
    with (reference/'RefinementCosts.csv').open(encoding='utf-8', newline='') as source:
        for row in csv.DictReader(source):
            case, size = row['case'], int(1000*float(row['dx_m']))
            rss = int(row['peak_rss_kib']) if row['peak_rss_kib'] else None
            if size in costs[case] or float(row['seconds']) <= 0 or (rss is not None and rss <= 0):
                raise ValueError('Invalid timing or memory measurement')
            costs[case][size] = [round(float(row['seconds']), 2), rss]
    if any(set(data) != {125, 250} for data in costs.values()):
        raise ValueError('Missing benchmark')
    return json.dumps(dict(windows=windows, depths=depths, costs=costs),
                      allow_nan=False, separators=(',', ':'))


def bypass_data():
    """Only peaks and simultaneous samples are needed on the phone."""
    cases = {m: {g: [] for g in (250, 125)} for m in ('cell', 'linear', 'area')}
    cases['bed'] = {250: [], 125: cases['area'][125]}
    # The two keys in bed mode identify the terrain, not the water cells.
    cases['replay'] = {mode: [] for mode in ('coarse', 'matched', 'fine')}
    for file in ('BypassPeaks', 'ValleyBedPeaks', 'WavePeaks'):
        path = root/'Tests/Reference'/(file+'.csv')
        with path.open(encoding='utf-8', newline='') as source:
            for row in csv.DictReader(source):
                if file == 'WavePeaks':
                    series = cases['replay'][row['mode']]
                elif file == 'ValleyBedPeaks':
                    if row['method'] != 'area':
                        continue
                    series = cases['bed'][250]
                    index = len(series)
                    for grid, name in [(250, 'coarse'), (125, 'fine')]:
                        if abs(max(cases['area'][grid][index]['peak'])-float(row[name+'_peak_m'])) > 1e-7:
                            raise ValueError('Bypass reference changed during terrain comparison')
                else:
                    series = cases[row['method']][int(row['grid_mm'])]
                if int(row['start_tick']) != 540+len(series):
                    raise ValueError('Missing or duplicated bypass run')
                peaks = [float(row[w+'_m']) for w in ('fl', 'fr', 'rl', 'rr')]
                matched = [float(row['matched_'+w+'_m']) for w in ('fl', 'fr', 'rl', 'rr')]
                step, hit = int(row['peak_step']), int(row['hit_step'])
                if not (all(0 <= v <= h < 100 for v, h in zip(matched, peaks))
                        and 0 <= step <= 4800 and -1 <= hit <= step
                        and (hit >= 0) == (max(peaks) >= .2)
                        and peaks[int(row['wheel'])] == max(peaks) == float(row['peak_m'])):
                    raise ValueError('Inconsistent bypass peak')
                series.append(dict(peak=peaks, matched=matched, step=step, hit=hit,
                                   anchor=int(row['matched_step'])))
    for grids in cases.values():
        for series in grids.values():
            if len(series) != 61 or any(r['anchor'] != ref['step']
                    for r, ref in zip(series, cases['cell'][125])):
                raise ValueError('Mismatched bypass sample time')
    if cases['cell'][250] != cases['area'][250]:
        raise ValueError('Inconsistent 25 cm area')
    del cases['bed'][125]  # reuse the fine run in the browser too

    def gauge(file, names):
        wave = []
        with (root/'Tests/Reference'/file).open(encoding='utf-8', newline='') as source:
            for row in csv.DictReader(source):
                depths = [float(row[key+'_m']) for key in names]
                if int(row['tick']) != len(wave) or not all(0 <= h < 100 for h in depths):
                    raise ValueError('Invalid bypass wave')
                wave.append([round(max(0, h-.65)*100000) for h in depths])
        if len(wave) != 721:
            raise ValueError('Incomplete wave')
        return wave

    wave = gauge('ValleyBedGauge.csv', ('parent', 'fine'))
    replay = gauge('WaveGauge.csv', ('coarse', 'matched', 'fine'))
    return json.dumps(dict(runs=cases, wave=wave, replay=replay), allow_nan=False, separators=(',', ':'))


def profile_data():
    """Pack selected times only. Preserve the threshold decisions from the raw series."""
    profiles = []
    modes = ('matched', 'fine')
    times = (150, 200, 250, 300, 400, 500, 540, 580, 600, 611, 624, 650, 700)
    fields = ('lower_m', 'in_m3_s', 'stored_m3', 'fall_m_s', 'axis_m', 'upper_m', 'area_m2', 'out_m3_s')
    folder = root/'Tests/Reference'
    with (folder/'ProfileSnapshots.csv').open(encoding='utf-8', newline='') as a, \
            (folder/'ProfileRecession.csv').open(encoding='utf-8', newline='') as b:
        samples, events = csv.DictReader(a), csv.DictReader(b)
        for x in range(36, 128):
            pair = []
            for mode in modes:
                row = next(events)
                if int(row['x_m']) != x or row['mode'] != mode:
                    raise ValueError('Missing profile or incorrect grid')
                y = float(row['axis_y_m'])
                if pair and y != pair[0]['y']:
                    raise ValueError('Mismatched sampling locations')
                data = []
                for t in times:
                    r = next(samples)
                    if int(r['x_m']) != x or r['mode'] != mode or int(r['tick']) != t:
                        raise ValueError('Unexpected profile time or position')
                    data.append([round(float(r[k]), 7) for k in fields])
                crossings = [float(row[k]) if row[k] else None for k in ('lower85_s', 'area70_s')]
                pair.append(dict(y=y, crossings=crossings, data=data))
            profiles.append(pair)
        if next(samples, None) or next(events, None):
            raise ValueError('Unexpected extra profiles')
    return json.dumps(dict(times=times, profiles=profiles), allow_nan=False, separators=(',', ':'))


def shift_data(ghost=False):
    """Compare only co-located patches. The first four metres are outside the new run."""
    folder = root/'Tests/Reference'
    modes = ('control', 'fixed', 'clock', 'ghost') if ghost else ('control', 'original', 'clock', 'shifted')
    prefix = 'Ghost' if ghost else 'Shift'
    keys = ('_m', '_stored_m3') if ghost else ('_lower_m', '_stored_m3')
    frames = {}
    with (folder/(prefix+'Profiles.csv')).open(encoding='utf-8', newline='') as source:
        for r in csv.DictReader(source):
            x = int(r['x_m'])
            frame = frames.setdefault(int(r['tick']), [None]*4 if ghost else [])
            if x != 36+len(frame):
                raise ValueError('Misplaced inlet shift profile')
            patch = []
            for mode in modes:
                depth, stored = (r[mode+k] for k in keys)
                if mode == 'shifted' and x < 40:
                    if depth or stored:
                        raise ValueError('Unexpected upstream measurement')
                    patch.append(None)
                else:
                    patch.append([round(float(depth), 8), round(float(stored), 6)])
            frame.append(patch)
    if 611 not in frames or len(frames) != 13 or any(len(f) != 92 for f in frames.values()):
        raise ValueError('Incomplete inlet shift measurements')
    trips = {mode: [] for mode in modes}
    sampled = {stride: {mode: [] for mode in modes} for stride in (2, 4)}
    with (folder/(prefix+'Peaks.csv')).open(encoding='utf-8', newline='') as source:
        for r in csv.DictReader(source):
            series = trips[r['mode']]
            peak, hit = float(r['peak_m']), int(r['hit_step'])
            if int(r['start_tick']) != 540+len(series) or (hit >= 0) != (peak >= .2):
                raise ValueError('Invalid inlet shift drive')
            series.append(peak)
            if ghost:
                for stride, data in sampled.items():
                    value = float(r[f'stride_{stride}_m'])
                    step = int(r[f'stride_{stride}_step'])
                    if not (0 <= value <= peak and 0 <= step <= 4800 and step % stride == 0):
                        raise ValueError('Invalid sampled wheel peak')
                    data[r['mode']].append(value)
    if any(len(s) != 61 for s in trips.values()):
        raise ValueError('Incomplete inlet shift drives')
    study = dict(frames=frames, trips=list(trips.values()))
    if ghost:
        study['sampled'] = {k: list(v.values()) for k, v in sampled.items()}
        keys = ('forward_m3', 'reverse_m3', 'in_m3', 'stored_m3', 'lost_m3', 'x_m4_s', 'y_m4_s')
        with (folder/'GhostBalance.csv').open(encoding='utf-8', newline='') as source:
            data = {r['mode']: [float(r[k]) for k in keys] for r in csv.DictReader(source)}
        study['budget'] = [data[k] for k in ('clock', 'ghost')]
        with (folder/'GhostWindow.csv').open(encoding='utf-8', newline='') as source:
            means = {(int(r['x_m']), r['mode']): float(r['mean_abs_m'])
                     for r in csv.DictReader(source) if int(r['samples']) == 111}
        study['means'] = [[means[x, k] for k in ('fixed', 'ghost')] for x in (40, 41, 90, 101)]
        for forward, reverse, net, stored, lost, *_ in study['budget']:
            if min(forward, reverse, stored, lost) < 0 or max(abs(forward-reverse-net),
                                                               abs(net-stored-lost)) > .00001:
                raise ValueError('Unbalanced inlet')
    return json.dumps(study, allow_nan=False, separators=(',', ':'))


def coupled_data():
    """Compact 0.1 s readings for both joins and the previous one-way replay."""
    folder = root/'Tests/Reference'
    modes = ('control', 'mixed', 'cut-control', 'replay', 'ghost')
    depths = {m: [] for m in modes}
    volumes = {m: [] for m in ('mixed', 'replay')}
    peaks = {m: [] for m in modes}
    with (folder/'CoupledGauge.csv').open(encoding='utf-8', newline='') as source:
        for i, row in enumerate(csv.DictReader(source)):
            if int(row['tick']) != i:
                raise ValueError('Missing coupled time')
            for m in modes:
                depths[m].append([round(float(row[f'{m}_{x}_m']), 8) for x in (40, 41, 90, 101)])
            for m in volumes:
                fields = ('west_m3', 'in_m3', 'back_m3', 'stored_m3', 'lost_m3', 'dam_m3')
                up, net, back, down, lost, dam = (float(row[f'{m}_{k}']) for k in fields)
                supply = dam if m == 'replay' else float(volumes[m][0][0]) if i else up
                if min(up, back, down, lost) < 0 or max(abs(up+net-supply), abs(down+lost-net)) > 1e-5:
                    raise ValueError('Unbalanced coupled gauges')
                volumes[m].append([round(v, 6) for v in (up, net, back, down, lost, dam)])
    with (folder/'CoupledPeaks.csv').open(encoding='utf-8', newline='') as source:
        for r in csv.DictReader(source):
            series = peaks[r['mode']]
            values = [float(r[key]) for key in ('peak_m', 'stride_2_m', 'stride_4_m')]
            if int(r['start_tick']) != 540+len(series) or not (0 <= values[2] <= values[1] <= values[0]) or (
                    int(r['hit_step']) >= 0) != (values[0] >= .2):
                raise ValueError('Invalid coupled drive')
            series.append(values)
    if any(len(depths[m]) != 721 or len(peaks[m]) != 61 for m in modes):
        raise ValueError('Incomplete coupled measurements')
    initial = volumes['mixed'][0][0]
    placement = placement_data(folder, peaks, initial)
    approach = placement_data(folder, peaks, initial, 'Approach', 'upstream')
    if approach['series']['mixed'] != placement['series']['mixed']:
        raise ValueError('Inconsistent 4 m baseline')
    placement['series']['upstream'] = approach['series']['upstream']
    placement['approach'] = approach['stats']
    uniform_data(folder, placement, peaks, initial)
    fixed_peaks = {}
    fixed = placement_data(folder, fixed_peaks, initial, 'Fixed', 'upstream')
    fixed['approach'] = fixed.pop('stats')
    uniform_data(folder, fixed, fixed_peaks, initial, 'FixedUniform')
    return json.dumps(dict(depths=depths, volumes=volumes, peaks=peaks, placement=placement,
                           fixed=dict(peaks=fixed_peaks, placement=fixed)),
                      allow_nan=False, separators=(',', ':'))


def placement_data(folder, peaks, initial, prefix='Placement', second='local'):
    """The volume comparison uses the same fixed section 48 m downstream for both cases."""
    def rows(name):
        with (folder/f'{prefix}{name}.csv').open(encoding='utf-8', newline='') as source:
            yield from csv.DictReader(source)

    modes = ('mixed', second)
    series = {key: [] for key in modes}
    for t, row in enumerate(rows('Gauge')):
        if int(row['tick']) != t:
            raise ValueError('Missing placement time')
        for mode in modes:
            up, net, down, lost = (float(row[f'{mode}_{k}_m3']) for k in ('up', 'net', 'down', 'lost'))
            if min(up, down, lost) < 0 or max(abs(up+net-initial), abs(down+lost-net)) > 1e-5:
                raise ValueError('Unbalanced common section')
            depths = [round(float(row[f'{mode}_{x}_m']), 8) for x in (84, 85, 90, 101)]
            series[mode].append([round(v, 6) for v in (up, net, down, lost)]+depths)
    peaks[second] = []
    baseline = []
    for row in rows('Peaks'):
        values = [float(row[k]) for k in ('peak_m', 'stride_2_m', 'stride_4_m')]
        dest = baseline if row['mode'] == 'mixed' else peaks[second]
        if (row['mode'] not in modes or int(row['start_tick']) != 540+len(dest) or
                not 0 <= values[2] <= values[1] <= values[0] or (int(row['hit_step']) >= 0) != (values[0] >= .2)):
            raise ValueError('Invalid placement drive')
        dest.append(values)
    if len(baseline) != 61 or baseline != peaks.setdefault('mixed', baseline) or len(peaks[second]) != 61 or len(series[second]) != 721:
        raise ValueError('Missing placement samples or changed baseline')
    stats = {key: dict(steps=0, seconds=[], cells=None) for key in modes}
    for i, row in enumerate(rows('Timing')):
        mode = modes[(i+i//2) % 2]
        data = stats[mode]
        seconds = float(row['seconds'])
        cells = int(row['west_cells'])+int(row['east_cells'])
        if (row['mode'] != mode or int(row['end_s']) != i//2+1 or int(row['order']) != i%2+1 or
                not seconds > 0 or int(row['steps']) < 1 or (prefix == 'Fixed' and int(row['steps']) != 400) or data['cells'] not in (None, cells)):
            raise ValueError('Invalid paired measurement')
        data['cells'] = cells
        data['steps'] += int(row['steps'])
        data['seconds'].append(seconds)
    if any(len(s['seconds']) != 72 for s in stats.values()):
        raise ValueError('Incomplete paired benchmark')
    return dict(series=series, stats=stats)


def uniform_data(folder, placement, peaks, initial, prefix='Uniform'):
    """Add the single-grid run to the same section and wheel comparisons."""
    series = placement['series']['uniform'] = []
    with (folder/f'{prefix}Gauge.csv').open(encoding='utf-8', newline='') as source:
        for tick, record in enumerate(csv.DictReader(source)):
            up, net, down, lost = (float(record[k+'_m3']) for k in ('up', 'net', 'down', 'lost'))
            depths = [round(float(record[f'x{x}_m']), 8) for x in (84, 85, 90, 101)]
            if (int(record['tick']) != tick or min(up, down, lost, *depths) < 0 or
                    max(abs(up+net-initial), abs(down+lost-net)) > 1e-5):
                raise ValueError('Invalid uniform gauge')
            series.append([round(v, 6) for v in (up, net, down, lost)]+depths)
    samples = peaks['uniform'] = []
    with (folder/f'{prefix}Peaks.csv').open(encoding='utf-8', newline='') as source:
        for record in csv.DictReader(source):
            values = [float(record[key]) for key in ('peak_m', 'stride_2_m', 'stride_4_m')]
            if (record['mode'] != 'uniform' or int(record['start_tick']) != 540+len(samples) or
                    not 0 <= values[2] <= values[1] <= values[0] or
                    (values[0] >= .2) != (int(record['hit_step']) >= 0)):
                raise ValueError('Invalid uniform drive')
            samples.append(values)
    if len(samples) != 61 or len(series) != 721:
        raise ValueError('Missing uniform results')


out = root / 'build/web'
out.mkdir(parents=True, exist_ok=True)
wasm = out / 'valley.wasm'
exports = 'tracks underpass forecastStart forecastStep fordStep reset advance gate breach measure terrain ramp pulse road drive pack buffer unpack'.split()
subprocess.run([sys.executable, '-m', 'ziglang', 'c++', '-target', 'wasm32-wasi',
                '-std=c++17', '-O3', '-s', '-fno-exceptions', '-fno-rtti', '-mexec-model=reactor',
                '-DFLUIDJENDACORE_API=', '-I', core / 'Public', '-I', host / 'Public',
                *['-Wl,--export=' + name for name in exports],
                lab / 'Web.cpp', lab / 'Channel.cpp', host / 'Private/Valley.cpp', host / 'Private/Checkpoint.cpp', core / 'Private/Flow.cpp', core / 'Private/Drainage.cpp',
                '-o', wasm], check=True)
template = (lab / 'index.html').read_text(encoding='utf-8')
for ext in ('css', 'html', 'js'):
    marker = '__UNDERPASS_' + ext.upper() + '__'
    assert template.count(marker) == 1
    template = template.replace(marker, '\n'.join((lab/(name+'.'+ext)).read_text(encoding='utf-8')
                                                for name in ('Underpass', 'Tracks')))
assert template.count('__WASM__') == template.count('__MEASUREMENTS__') == 1
template = template.replace('__MEASUREMENTS__', comparison_data())
ford = (lab / 'Ford.js').read_text(encoding='utf-8')
assert template.count('__FORD_SCRIPT__') == ford.count('__FORD_DATA__') == 1
template = template.replace('__FORD_SCRIPT__', ford.replace('__FORD_DATA__', ford_data()))
drives = (lab / 'Drives.js').read_text(encoding='utf-8')
assert template.count('__DRIVE_SCRIPT__') == drives.count('__DRIVE_DATA__') == 1
template = template.replace('__DRIVE_SCRIPT__', drives.replace('__DRIVE_DATA__', drive_data()))
study = (lab / 'Reliability.js').read_text(encoding='utf-8')
assert template.count('__RELIABILITY_SCRIPT__') == study.count('__RELIABILITY_DATA__') == 1
template = template.replace('__RELIABILITY_SCRIPT__', study.replace('__RELIABILITY_DATA__', reliability_data()))
bypass = (lab / 'Bypass.js').read_text(encoding='utf-8')
assert template.count('__BYPASS_SCRIPT__') == bypass.count('__BYPASS_DATA__') == 1
template = template.replace('__BYPASS_SCRIPT__', bypass.replace('__BYPASS_DATA__', bypass_data()))
profiles = (lab / 'Profiles.js').read_text(encoding='utf-8')
assert template.count('__PROFILE_SCRIPT__') == profiles.count('__PROFILE_DATA__') == 1
template = template.replace('__PROFILE_SCRIPT__', profiles.replace('__PROFILE_DATA__', profile_data()))
shift = (lab / 'Shift.js').read_text(encoding='utf-8')
assert template.count('__SHIFT_SCRIPT__') == shift.count('__SHIFT_DATA__') == 1
assert shift.count('__GHOST_DATA__') == 1
shift = shift.replace('__SHIFT_DATA__', shift_data()).replace('__GHOST_DATA__', shift_data(ghost=True))
template = template.replace('__SHIFT_SCRIPT__', shift)
assert template.count('__FORECAST_SCRIPT__') == 1
coupled = (lab / 'Coupled.js').read_text(encoding='utf-8')
assert template.count('__COUPLED_SCRIPT__') == coupled.count('__COUPLED_DATA__') == 1
template = template.replace('__COUPLED_SCRIPT__', coupled.replace('__COUPLED_DATA__', coupled_data()))
template = template.replace('__FORECAST_SCRIPT__', (lab / 'Forecast.js').read_text(encoding='utf-8'))
compiled = template.replace('__WASM__', base64.b64encode(wasm.read_bytes()).decode('ascii'))
(out / 'FluidJenda.html').write_text(compiled, encoding='utf-8')
