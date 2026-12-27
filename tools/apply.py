#!/usr/bin/env python3
"""Puts Lithium's changes into a Chromium source tree.

Two things are applied:

  src/      new files, copied to the same path inside Chromium
  patches/  changes to existing files, in the order listed in patches/series

The script can be run again at any time. It keeps the original of every file
it changes in <source>/.lithium/original, always starts from those, and only
writes files whose content really differs. Unchanged files keep their
timestamps, so a rebuild compiles no more than it has to.

Usage: tools/apply.py <source directory> [--revert]
"""

import argparse
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
OVERLAY = ROOT / 'src'
PATCHES = ROOT / 'patches'
HEADER = re.compile(r'^(?:---|\+\+\+) (?:[ab]/)?(\S+)', re.M)


def read_series():
    lines = (PATCHES / 'series').read_text().splitlines()
    return [PATCHES / line.strip() for line in lines
            if line.strip() and not line.startswith('#')]


def patched_paths(patch):
    """Returns the files that `patch` creates, changes or deletes."""
    # Only headers count, not removed or added lines that look like them.
    paths = set()
    previous = ''
    for line in patch.read_text().splitlines():
        if line.startswith('+++ ') and previous.startswith('--- '):
            for header in (previous, line):
                path = HEADER.match(header).group(1)
                if path != '/dev/null':
                    paths.add(path)
        previous = line
    return paths


def build_result(source, originals, series, staging):
    """Applies the whole series to pristine copies inside `staging`."""
    touched = set()
    for patch in series:
        touched |= patched_paths(patch)
    for path in touched:
        saved = originals / path
        current = saved if saved.exists() else source / path
        if (originals / (path + '.absent')).exists() or not current.exists():
            continue
        target = staging / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(current, target)
    failed = []
    for patch in series:
        result = subprocess.run(
            ['patch', '-p1', '--no-backup-if-mismatch', '-F2', '-s',
             '-d', str(staging), '-i', str(patch)],
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode:
            failed.append(f'{patch.relative_to(ROOT)}\n{result.stdout}')
    if failed:
        sys.exit('These patches do not apply:\n\n' + '\n'.join(failed))
    return touched


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=pathlib.Path)
    parser.add_argument('--revert', action='store_true',
                        help='restore the original Chromium files')
    options = parser.parse_args()
    source = options.source.resolve()
    if not (source / 'chrome/VERSION').exists():
        sys.exit(f'{source} is not a Chromium source tree')

    originals = source / '.lithium/original'
    state_file = source / '.lithium/state.json'
    previous = set()
    if state_file.exists():
        previous = set(json.loads(state_file.read_text()))

    with tempfile.TemporaryDirectory(prefix='lithium-') as name:
        staging = pathlib.Path(name)
        touched = set()
        if not options.revert:
            touched = build_result(source, originals, read_series(), staging)
            for path in OVERLAY.rglob('*'):
                if path.is_file():
                    relative = path.relative_to(OVERLAY)
                    target = staging / relative
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(path, target)
                    touched.add(str(relative))

        # Save the originals before anything in the tree changes.
        for path in touched - previous:
            saved = originals / path
            saved.parent.mkdir(parents=True, exist_ok=True)
            if (source / path).exists():
                if not saved.exists():
                    shutil.copy2(source / path, saved)
            else:
                (originals / (path + '.absent')).touch()

        # Recorded before writing: a rerun then repairs an interrupted run.
        state_file.write_text(json.dumps(sorted(touched | previous)))

        changed = 0
        for path in sorted(touched | previous):
            target = source / path
            if path in touched:
                result = staging / path
            else:
                result = originals / path
            if not result.exists():
                if target.exists():
                    target.unlink()
                    changed += 1
                continue
            content = result.read_bytes()
            if target.exists() and target.read_bytes() == content:
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            # A plain write gives the file a new timestamp on purpose.
            target.write_bytes(content)
            target.chmod(result.stat().st_mode)
            changed += 1

    state_file.write_text(json.dumps(sorted(touched)))
    print(f'{len(touched)} files belong to Lithium, {changed} updated')


if __name__ == '__main__':
    main()
