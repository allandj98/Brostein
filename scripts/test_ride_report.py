import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from ride_report import MIB, ROUTES, metrics, report


class ReportTests(unittest.TestCase):
    def test_percentiles_and_memory(self):
        data = metrics(range(1, 101), [(0, MIB, MIB), (5, 3*MIB, 4*MIB)], 5)
        self.assertEqual(data[1:], [50.5, 95, 99, 1, 3, 3, 2, 4])

    def test_reject_incomplete(self):
        for frames, memory in [([20], [(0, 1, 1)]), ([10]*30000, [(0, 1, 1), (300, 2, 2)])]:
            with self.assertRaises(ValueError):
                metrics(frames, memory, 300)

    def test_series(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for scenario in (*ROUTES, 'long'):
                duration = 3600 if scenario == 'long' else 300
                for run in range(1, 2 if scenario == 'long' else 4):
                    folder = root / f'{scenario}-{run}'
                    folder.mkdir()
                    meta = dict(scenario=scenario, run=run, process=7, build='test',
                                device='TEST-RIDER-123', notes='FREE-TEXT-MARKER',
                                future={'token': 'TEST-CREDENTIAL-456'},
                                loadSeconds=None if scenario == 'menu' else run)
                    (folder / 'run.json').write_text(json.dumps(meta), encoding='utf-8-sig')
                    (folder / 'frames.csv').write_text(
                        'ProcessID,SwapChainAddress,MsBetweenPresents\n7,A,0\n' + '7,A,100\n' * (duration*10))
                    (folder / 'memory.csv').write_text('seconds,privateBytes,workingSet\n' +
                        ''.join(f'{t},{MIB*(1+t//600)},{MIB}\n' for t in range(0, duration, 5)))
            output = report(root)
            self.assertEqual(output.count('| median |'), 4)
            self.assertIn('50-60 min: 6.0', output)
            share = report(root, share=True)
            self.assertEqual(share, output.split('\n\n', 1)[1])
            for marker in ('TEST-RIDER-123', 'FREE-TEXT-MARKER', 'TEST-CREDENTIAL-456'):
                self.assertIn(marker, output)
                self.assertNotIn(marker, share)
            meta['build'] = 'other'
            (folder / 'run.json').write_text(json.dumps(meta))
            with self.assertRaisesRegex(ValueError, 'Configuration'):
                report(root)

            with self.assertRaisesRegex(ValueError, 'Configuration'):
                report(root, share=True)

    def test_share_error_omits_path(self):
        with tempfile.TemporaryDirectory(prefix='PRIVATE-MARKER') as root:
            result = subprocess.run([sys.executable, str(Path(__file__).with_name('ride_report.py')),
                                     root, '--share'], capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, '')
            self.assertNotIn('PRIVATE-MARKER', result.stderr)
