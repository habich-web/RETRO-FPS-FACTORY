"""Compare two benchmark executables, reporting raw samples and averages.
Usage: python tests/compare_squad_benchmark.py /path/to/old /path/to/new
"""
import re
import subprocess
import statistics
import sys

def measure(path, count=5):
    samples = []
    for _ in range(count):
        output = subprocess.check_output([path], text=True, timeout=30)
        match = re.search(r'milliseconds=([0-9.]+)', output)
        if not match:
            raise ValueError(f'Unexpected benchmark output: {output!r}')
        samples.append(float(match.group(1)))
    return samples

if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('Usage: compare_squad_benchmark.py OLD_EXE NEW_EXE')
    old, new = (measure(path) for path in sys.argv[1:])
    for label, samples in [('old', old), ('new', new)]:
        print(f'{label}: samples={samples} mean_ms={statistics.mean(samples):.4f} median_ms={statistics.median(samples):.4f}')
    print(f'change_percent={(statistics.mean(new)/statistics.mean(old)-1)*100:.2f}')
