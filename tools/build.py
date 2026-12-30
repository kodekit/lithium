#!/usr/bin/env python3
"""Configures and compiles Lithium.

Usage: tools/build.py <source directory> --args mac-x64 [options]

--shard I/N compiles only the I-th of N equal parts of the object files. CI
uses it to spread the compile over several machines that share a ccache.
--minutes stops cleanly after a while, so that CI can save what is done.
"""

import argparse
import collections
import hashlib
import os
import pathlib
import re
import platform
import shutil
import signal
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
TARGETS = ['chrome']
if platform.system() == 'Linux':
    TARGETS.append('chrome_sandbox')


def write_args(out, names, ccache):
    parts = [(ROOT / 'args' / f'{name}.gn').read_text()
             for name in ['common', *names]]
    if ccache:
        # ccache cannot handle Clang modules.
        parts.append('cc_wrapper = "ccache"\nuse_clang_modules = false\n'
                     'clang_use_chrome_plugins = false\n')
    text = '\n'.join(parts)
    args = out / 'args.gn'
    if not args.exists() or args.read_text() != text:
        out.mkdir(parents=True, exist_ok=True)
        args.write_text(text)


def write_shard(ninja, out, shard):
    index, count = (int(n) for n in shard.split('/'))
    listing = subprocess.run([ninja, '-C', out, '-t', 'inputs', *TARGETS],
                             check=True, stdout=subprocess.PIPE, text=True)
    objects = [line for line in listing.stdout.splitlines()
               if line.endswith('.o')]
    toolchains = collections.Counter(
        '(target)' if o.startswith('obj/') else o.split('/')[0]
        for o in objects)
    print(f'Object files per toolchain: {dict(toolchains)}', flush=True)
    # Tools that run during the build do not need Blink. If one does, every
    # shard compiles all of it before anything else.
    twice = [o for o in objects if not o.startswith('obj/')
             and '/obj/third_party/blink/renderer/core/' in o]
    if twice:
        sys.exit(f'Blink would be compiled twice, for example {twice[0]}')
    mine = [o for o in objects
            if int(hashlib.md5(o.encode()).hexdigest(), 16) % count
            == index - 1]
    print(f'Shard {shard}: {len(mine)} of {len(objects)} object files',
          flush=True)
    escaped = ' $\n  '.join(o.replace(' ', '$ ') for o in mine)
    (out / 'shard.ninja').write_text(
        f'include build.ninja\nbuild lithium_shard: phony $\n  {escaped}\n')
    command = ['-f', 'shard.ninja', 'lithium_shard']
    # The tools that run during the build are compiled by every shard. Stop when
    # that is most of the work: some tool then contains much of the browser.
    plan = subprocess.run([ninja, '-C', out, '-n', '-v', *command], check=True,
                          stdout=subprocess.PIPE, text=True).stdout
    total = len(set(re.findall(r' -o (\S+\.o)\b', plan)))
    print(f'This shard compiles {total} files, {len(mine)} of its own',
          flush=True)
    # Usually 1.4 times its own files, and 1.7 on Apple silicon for Intel.
    if total > 2.5 * len(mine):
        sys.exit('Too much would be compiled by every shard')
    return command


def run(command, minutes):
    """Runs a command; returns None when it had to be stopped in time."""
    process = subprocess.Popen(command)
    try:
        return process.wait(minutes * 60 if minutes else None)
    except subprocess.TimeoutExpired:
        print(f'Stopping after {minutes} minutes', flush=True)
        process.send_signal(signal.SIGINT)
        process.wait()
        return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=pathlib.Path)
    parser.add_argument('--args', nargs='+', required=True, metavar='NAME',
                        help='files from args/ to use, besides common.gn')
    parser.add_argument('--out', default='out/Lithium')
    parser.add_argument('--shard')
    parser.add_argument('--minutes', type=float)
    parser.add_argument('--keep-going', type=int, default=1)
    parser.add_argument('--no-ccache', action='store_true')
    options = parser.parse_args()

    source = options.source.resolve()
    out = source / options.out
    system = 'mac' if platform.system() == 'Darwin' else 'linux64'
    ninja = source / 'third_party/ninja/ninja'
    use_ccache = not options.no_ccache and shutil.which('ccache') is not None
    write_args(out, options.args, use_ccache)
    # Identify the compiler by its version. Hashing the binary for every file
    # is slow, and its timestamp differs between machines.
    revision = source / 'third_party/llvm-build/Release+Asserts'
    revision = (revision / 'cr_build_revision').read_text().strip()
    os.environ.setdefault('CCACHE_COMPILERCHECK', f'string:{revision}')
    subprocess.run([source / 'buildtools' / system / 'gn', 'gen', out,
                    '--fail-on-unused-args'], cwd=source, check=True)

    command = [ninja, '-C', out, '-k', str(options.keep_going)]
    if options.shard:
        command += write_shard(ninja, out, options.shard)
    else:
        command += TARGETS
    started = time.monotonic()
    result = run(command, options.minutes)
    print(f'ninja ran for {(time.monotonic() - started) / 60:.0f} minutes',
          flush=True)
    if result is None:
        # Not a failure for a shard: the final job compiles what is left.
        sys.exit(0 if options.shard else 1)
    sys.exit(result)


if __name__ == '__main__':
    main()
