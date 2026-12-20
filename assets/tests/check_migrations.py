"""Build two deliberately broken adapters in a temporary directory, then replay both."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
original = (root / 'adapter/timer16.c').read_text(encoding='utf-8')
mistakes = [
    ('lost unit conversion', 'UINT32_C(10)', 'UINT32_C(1)'),
    ('lost 16-bit reduction', 'const uint16_t delta = (uint16_t)', 'const uint32_t delta = (uint32_t)'),
]


def build_and_run(folder, text):
    adapter = folder / 'variant.c'
    adapter.write_text(text, encoding='utf-8')
    binary = folder / 'replay'
    cmd = [os.getenv('CC', 'cc'), '-std=c99', '-Wall', '-Wextra', '-Werror', '-O2',
           '-I', str(root / 'core'), '-I', str(root / 'adapter'),
           str(root / 'core/hold.c'), str(adapter), str(root / 'tests/replay.c'),
           '-o', str(binary)]
    subprocess.run(cmd, check=True)
    return subprocess.run([str(binary)], text=True, capture_output=True)


def main():
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        good = build_and_run(folder, original)
        good.check_returncode()
        print(good.stdout.rstrip())
        for name, old, new in mistakes:
            if original.count(old) != 1:
                raise ValueError('Update the demonstration for the current adapter')
            actual = build_and_run(folder, original.replace(old, new))
            if actual.returncode != 1 or 'FAIL line' not in actual.stderr:
                raise RuntimeError(f'{name} not detected by the test: {actual}')
            print(f'Caught {name}: {actual.stderr.strip()}')


if __name__ == '__main__':
    main()
