"""Summarize or compare Windows benchmark series without mixing configurations."""
import argparse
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


def read_series(root):
    config = None
    rows = {}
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
        rows[scenario] = runs
    return config, rows, memory


def compare(before, after):
    # Build identifiers may differ. Drivers, graphics and all other
    # measurements of the test environment must still match.
    old, baseline, _ = read_series(before)
    new, candidate, _ = read_series(after)
    for meta in (old, new):
        for key in ('build', 'executableSha256'):
            meta.pop(key)
        if not all(meta.get(k) for k in ('graphics', 'cpu', 'gpu', 'ramGiB', 'windows', 'presentMon', 'manualWatts')):
            raise ValueError('Missing benchmark configuration')
    if old != new:
        raise ValueError('Configuration changed between series')
    lines = ['Difference (after minus before). Three-run medians except long (one run).', '',
             '| Scenario | FPS | p50 ms | p95 ms | p99 ms | Peak private MiB | Peak WS MiB | Load s |',
             '|' + '---|' * 8]
    for scenario in baseline:
        first, last = baseline[scenario][-1], candidate[scenario][-1]
        values = [f'{last[i] - first[i]:+.2f}' for i in (0, 1, 2, 3, 5, 8)]
        values.append('-' if scenario == 'menu' else f'{last[9] - first[9]:+.2f}')
        lines.append('| ' + ' | '.join([scenario, *values]) + ' |')
    return '\n'.join(lines)


def report(root, *, share=False):
    config, rows, memory = read_series(root)
    lines = ['| Scenario | Run | FPS | p50 ms | p95 ms | p99 ms | Private MiB start | Peak | End | Delta | Peak WS MiB | Load s |',
             '|' + '---|' * 12]
    for scenario, runs in rows.items():
        for label, row in zip(('1', '2', '3', 'median'), runs):
            data = ['-' if x is None else f'{x:.2f}' for x in row]
            lines.append('| ' + ' | '.join([scenario, label, *data]) + ' |')
    # The final series is the hour-long ride. Keep trends visible behind the peak.
    lines.extend(['', 'Private MiB, median per 10 min (long, Tryvann)', ''])
    for start in range(0, 3600, 600):
        chunk = [p / MIB for t, p, _ in memory if start <= t < start + 600]
        lines.append(f'- {start//60}-{start//60+10} min: {statistics.median(chunk):.1f}')
    # Compare all configuration fields locally, but publish only fixed labels
    # and calculated numbers. New metadata fields stay private by default.
    summary = '\n'.join(lines)
    return summary if share else json.dumps(config, indent=2) + '\n\n' + summary


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--share', action='store_true', help='Only fixed labels and numeric results')
    parser.add_argument('--baseline', type=Path, help='Compare against this earlier series, numeric results only')
    args = parser.parse_args()
    try:
        print(compare(args.baseline, args.folder) if args.baseline else report(args.folder, share=args.share))
    except (OSError, ValueError, KeyError, TypeError, csv.Error, OverflowError):
        if not args.share and not args.baseline:
            raise
        sys.exit('Invalid measurement series. Review the original locally.')
