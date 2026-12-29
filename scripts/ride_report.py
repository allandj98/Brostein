"""Summarize a single Windows benchmark series without mixing configurations."""
import csv
import json
import math
import statistics
import sys
from pathlib import Path

ROUTES = ('menu', 'tryvann', 'kongsveien', 'solerna-13')
MIB = 1024 ** 2


def metrics(frames, memory, seconds):
    values = sorted(frames)
    if not values or any(not math.isfinite(x) or x <= 0 for x in values):
        raise ValueError('Invalid frame times')
    elapsed = sum(values) / 1000
    if abs(elapsed - seconds) > seconds * .03:
        raise ValueError(f'Frame coverage {elapsed:.1f}s, expected {seconds}s')
    if (not memory or memory[0][0] > 5 or memory[-1][0] < seconds - 10
            or any(not 0 < b[0] - a[0] <= 10 for a, b in zip(memory, memory[1:]))):
        raise ValueError('Incomplete memory sampling')
    private = [p / MIB for _, p, _ in memory]
    result = [len(values) / elapsed, statistics.median(values)]
    result.extend(values[math.ceil(len(values) * q) - 1] for q in (.95, .99))
    result.extend([private[0], max(private), private[-1], private[-1] - private[0],
                   max(w for _, _, w in memory) / MIB])
    return result


def read_run(folder, scenario, run):
    meta = json.loads((folder / 'run.json').read_text(encoding='utf-8-sig'))
    if (meta.pop('scenario'), meta.pop('run')) != (scenario, run):
        raise ValueError(f'Wrong run in {folder}')
    pid = meta.pop('process')
    load = meta.pop('loadSeconds')
    if scenario != 'menu' and (not load or not math.isfinite(load) or load <= 0):
        raise ValueError(f'Invalid load time in {folder}')
    with (folder / 'frames.csv').open(encoding='utf-8-sig') as stream:
        chains = {}
        for row in csv.DictReader(stream):
            if int(row['ProcessID']) == pid:
                chain = chains.setdefault(row['SwapChainAddress'], [])
                ms = float(row['MsBetweenPresents'])
                if chain or ms:
                    chain.append(ms)
    if len(chains) != 1:
        raise ValueError(f'Expected one swap chain for DRIV in {folder}')
    with (folder / 'memory.csv').open(encoding='utf-8-sig') as stream:
        memory = [(int(r['seconds']), int(r['privateBytes']), int(r['workingSet']))
                  for r in csv.DictReader(stream)]
    result = metrics(next(iter(chains.values())), memory, 3600 if scenario == 'long' else 300)
    return meta, result + [load], memory


def report(root):
    config = None
    lines = ['| Scenario | Run | FPS | p50 ms | p95 ms | p99 ms | Private MiB start | Peak | End | Delta | Peak WS MiB | Load s |',
             '|' + '---|' * 12]
    for scenario in (*ROUTES, 'long'):
        runs = []
        for run in range(1, 2 if scenario == 'long' else 4):
            meta, row, memory = read_run(root / f'{scenario}-{run}', scenario, run)
            if config is None:
                config = meta
            if config != meta:
                raise ValueError(f'Configuration changed at {scenario}-{run}')
            runs.append(row)
        if len(runs) == 3:
            runs.append([statistics.median(col) if col[0] is not None else None for col in zip(*runs)])
        for label, row in zip(('1', '2', '3', 'median'), runs):
            data = ['-' if x is None else f'{x:.2f}' for x in row]
            lines.append('| ' + ' | '.join([scenario, label, *data]) + ' |')
    # The final series is the hour-long ride. Keep trends visible behind the peak.
    lines.extend(['', 'Private MiB, median per 10 min (long, Tryvann)', ''])
    for start in range(0, 3600, 600):
        chunk = [p / MIB for t, p, _ in memory if start <= t < start + 600]
        lines.append(f'- {start//60}-{start//60+10} min: {statistics.median(chunk):.1f}')
    return json.dumps(config, indent=2) + '\n\n' + '\n'.join(lines)


if __name__ == '__main__':
    print(report(Path(sys.argv[1])))
